// MeshForge, for agents.

#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/UToolsetRegistry.h"
#include "ToolsetRegistry/ToolCallAsyncResult.h"
#include "MeshForgeToolsetTypes.h"
#include "MeshForgePipeline.h"
#include "MeshPartPivotsPipeline.h"
#include "MeshPartSplitter.h"
#include "MeshForgeToolset.generated.h"

/**
 * A generation batch, completed.
 *
 * A typed result rather than UToolCallAsyncResultString, so the agent gets the definitions and their
 * import outcomes as structure instead of prose it has to parse. The base class finds the schema by
 * reflecting over the property literally named `Value`.
 */
UCLASS(BlueprintType)
class MESHFORGETOOLSET_API UToolCallAsyncResultMeshGeneration : public UToolCallAsyncResult
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "MeshForge")
	bool SetValue(const FMeshGenerationReport& InValue)
	{
		return MaybeBroadcastSuccessfulCompletion(FMeshGenerationReport(InValue), Value);
	}

	UPROPERTY(BlueprintReadOnly, Category = "MeshForge")
	FMeshGenerationReport Value;
};

/** One picture, drawn and ingested. */
UCLASS(BlueprintType)
class MESHFORGETOOLSET_API UToolCallAsyncResultMeshImage : public UToolCallAsyncResult
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "MeshForge")
	bool SetValue(const FMeshImageInfo& InValue)
	{
		return MaybeBroadcastSuccessfulCompletion(FMeshImageInfo(InValue), Value);
	}

	UPROPERTY(BlueprintReadOnly, Category = "MeshForge")
	FMeshImageInfo Value;
};

/** One import, completed. */
UCLASS(BlueprintType)
class MESHFORGETOOLSET_API UToolCallAsyncResultMeshImport : public UToolCallAsyncResult
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "MeshForge")
	bool SetValue(const FMeshImportOutcome& InValue)
	{
		return MaybeBroadcastSuccessfulCompletion(FMeshImportOutcome(InValue), Value);
	}

	UPROPERTY(BlueprintReadOnly, Category = "MeshForge")
	FMeshImportOutcome Value;
};

/**
 * Generate static meshes from images and prompts, and finish them for a game.
 *
 * An adapter and nothing more: every tool here forwards to MeshForge's subsystem, which owns the
 * pipeline. Deliberately absent, and this is a design decision rather than an omission: there is no
 * tool that writes a credential, and none that deletes a generated asset. An agent that can spend
 * somebody's API budget should not also be able to store the key that pays for it, and a mesh that
 * took a minute of GPU time should be deleted by a person in the Content Browser.
 */
UCLASS(BlueprintType)
class MESHFORGETOOLSET_API UMeshForgeToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:

	/**
	 * The version an agent is told it is talking to, read from this plugin's own descriptor.
	 *
	 * Defined in the .cpp deliberately. UE_PLUGIN_NAME is a private UBT definition, correct
	 * only inside this module; a body here in a public header would resolve it to whichever
	 * plugin included the header. Nothing in this class is a second copy of the version, so
	 * there is nothing here that can drift from it.
	 */
	virtual FString GetToolsetVersion() const override;

	// ---------------------------------------------------------------------------------------------
	// Discovery
	// ---------------------------------------------------------------------------------------------

	/**
	 * Every mesh provider installed, and whether each can generate right now.
	 *
	 * Call this before anything else. An empty list is normal rather than an error - MeshForge ships
	 * no provider of its own, so a project with no provider plugin enabled has none.
	 *
	 * @return One entry per provider. Read Caps.bRequiresImage before writing a prompt-only definition.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Discovery")
	static TArray<FMeshProviderInfo> ListMeshProviders();

	/**
	 * Every mesh definition in the project.
	 *
	 * @param PathFilter Content path to search under. Empty searches the project's MeshForge output folder.
	 * @return One entry per definition, with its status and what it has produced.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Discovery")
	static TArray<FMeshDefInfo> ListMeshDefinitions(const FString& PathFilter);

	/**
	 * One mesh definition in full.
	 *
	 * @param DefinitionPath Content path, as returned by List Mesh Definitions.
	 * @return Its authoring, its status and its last import.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Discovery")
	static FMeshDefInfo GetMeshDefinition(const FString& DefinitionPath);

	// ---------------------------------------------------------------------------------------------
	// Authoring
	// ---------------------------------------------------------------------------------------------

	/**
	 * Create a mesh definition. Does not generate anything.
	 *
	 * Creating and generating are separate on purpose: on a metered provider, generating is the call
	 * that costs money, and it should be a decision rather than a side effect.
	 *
	 * Describe the object rather than a picture of it. "A dented steel ammunition crate with rope
	 * handles" is a prop; "a photo of a crate on a white background, studio lighting" puts the studio
	 * into the mesh.
	 *
	 * @param AssetName Name for the new asset, e.g. "MD_AmmoCrate". Sanitised, and made unique.
	 * @param Spec What to generate and how to finish it. Leave fields at their defaults to inherit the project's.
	 * @return The definition just created.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Authoring")
	static FMeshDefInfo CreateMeshDefinition(const FString& AssetName, const FMeshDefSpec& Spec);

	/**
	 * Change how a definition is generated - seed, quality, polygon budget, texture size.
	 *
	 * Takes effect on the next generation; it does not change a mesh already imported.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param Control The new settings, in full. Fields not set take their defaults.
	 * @return The definition as it now stands.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Authoring")
	static FMeshDefInfo SetMeshControl(const FString& DefinitionPath, const FMeshControl& Control);

	/**
	 * Change how a definition's mesh is finished - collision, lightmap UVs, Nanite, scale, pivot.
	 *
	 * Cheap, and worth reaching for before regenerating anything: none of this needs a GPU, costs
	 * money or waits on a provider. Call Refinish Mesh afterwards to apply it to a mesh already
	 * imported.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param Finish The new settings, in full.
	 * @return The definition as it now stands.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Authoring")
	static FMeshDefInfo SetMeshFinishSettings(const FString& DefinitionPath, const FMeshFinishSettings& Finish);

	// ---------------------------------------------------------------------------------------------
	// Generation
	// ---------------------------------------------------------------------------------------------

	/**
	 * Estimate what generating these definitions would cost, without generating anything.
	 *
	 * Call this before Generate Meshes on any provider whose Caps say bIsMetered. On a local provider
	 * it reports zero, which is the honest answer rather than a refusal to say.
	 *
	 * @param DefinitionPaths Content paths of the definitions to price.
	 * @return One line per definition saying what it would spend and how long it would take.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Generation")
	static TArray<FString> EstimateMeshGeneration(const TArray<FString>& DefinitionPaths);

	/**
	 * Generate meshes for these definitions, then import the first success of each.
	 *
	 * **This is the call that spends.** On a metered provider every variant is billed the moment it
	 * is submitted, kept or discarded - call Estimate Mesh Generation first.
	 *
	 * Completes when every definition has finished or failed. A definition that fails does not stop
	 * the others; read each entry's LastError in the result.
	 *
	 * @param DefinitionPaths Content paths of the definitions to generate.
	 * @return The batch, its counts, and every definition's final state.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Generation")
	static UToolCallAsyncResultMeshGeneration* GenerateMeshes(const TArray<FString>& DefinitionPaths);

	// ---------------------------------------------------------------------------------------------
	// Import
	// ---------------------------------------------------------------------------------------------

	/**
	 * Import a take that has already been generated, replacing whatever this definition imported before.
	 *
	 * For choosing a different candidate than the one that was imported automatically.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param MeshId Which take. Empty takes the selected one, or the only one that worked.
	 * @return What the import produced, including anything that succeeded imperfectly.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Import")
	static UToolCallAsyncResultMeshImport* ImportMeshCandidate(const FString& DefinitionPath, const FString& MeshId);

	/**
	 * Re-apply a definition's finish settings to the mesh it already imported.
	 *
	 * The cheap loop: collision, scale, pivot, Nanite and lightmap UVs all change here with no
	 * generation, no download and no money. Reach for this before regenerating.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @return What changed, and anything that could not be done.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Import")
	static FMeshImportOutcome RefinishMesh(const FString& DefinitionPath);

	/**
	 * Run a definition's post-processing chain, then re-import what comes out.
	 *
	 * **On a metered step this is the call that spends.** Retexturing is the common one, and it is
	 * the cheap way to iterate: the geometry is untouched, so three surfaces on one shape cost three
	 * retextures rather than three generations. Call List Pipelines with kind Post to see what is
	 * installed and what each costs, and Set Pipeline to put one on the Post stage.
	 *
	 * Works on whichever mesh the definition would use - the one supplied on its Mesh stage, or the
	 * chosen take if it generated one. A definition with neither is refused rather than started.
	 *
	 * Completes when the chain has finished and the result is imported, which on a hosted step is
	 * one to several minutes.
	 *
	 * @param DefinitionPath Content path of the definition. It needs at least one enabled Post step.
	 * @param StepIndex Zero-based index to run only that step with its configured input; -1 runs the chain.
	 * Missing saved prerequisites are refused; they are never run implicitly. Call List Post Inputs to choose another input.
	 * @return What the re-import produced, including anything that succeeded imperfectly. A step that
	 * makes an asset rather than a mesh - an inventory item - leaves this unchanged; its asset is the
	 * newest entry in List Post Inputs.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Post")
	static UToolCallAsyncResultMeshImport* RunPostProcessing(const FString& DefinitionPath, int32 StepIndex = -1);

	/** List saved post outputs, including older takes predating per-step history. Two ways to start a step
	 * from one, both set through ObjectTools on the step. A fixed asset: set InputSource to SelectedMesh and
	 * InputMesh to the asset - a static mesh for a geometry step, or whatever a native step accepts. A step's
	 * run: set InputSource to StepOutput, InputStepId to the output's stepId, and InputTakeId to its takeId,
	 * or empty to follow that step's latest run. The Mesh stage's finished takes are listed too, with step
	 * "Mesh stage", no asset, and the stepId that names that stage: its takeId picks one take, and empty
	 * follows the take selected in the Takes tab. */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Post")
	static TArray<FMeshPostOutput> ListPostInputs(const FString& DefinitionPath);

	/**
	 * Work a step a person finishes - sculpting in the editor, say - without a mouse or a keyboard.
	 *
	 * Run Post Processing stops at such a step and waits. This sends it one command at a time: the words
	 * are the step's own, and "help" lists them. A step that hands the mesh to another program, like Edit
	 * in Blender, takes none. The command goes to the session the chain is waiting on, or else to the last
	 * one the step started, so a sculpt left open before the editor closed can still be finished.
	 *
	 * A step with a window of its own takes commands too, with no session: the Garment Studio on a garment
	 * fit step ("open" first, then pose, place, sculpt, wrap, finish).
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param StepIndex Zero-based index of the step in the definition's post chain.
	 * @param Command One command, with its arguments separated by spaces - "help" first.
	 * @return The step's reply: what it did and where it stands.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Post")
	static FString SendInteractiveStepCommand(const FString& DefinitionPath, int32 StepIndex, const FString& Command);

	/**
	 * Set a definition's whole post-processing chain, in order, replacing whatever was there.
	 *
	 * **The whole list rather than one step, because the order is the meaning.** Unwrapping before
	 * retopology throws the UVs away; baking maps before decimating bakes detail the decimation then
	 * removes. An add-one-step tool would let a chain be built in an order nobody stated.
	 *
	 * Class names come from List Pipelines with kind Post. An empty list clears the stage, which is
	 * how a definition goes back to importing its mesh as generated. A step another plugin registered
	 * is listed there by its id - "NP_Clothing.ClothingItem" - and is passed here the same way.
	 *
	 * Creates the steps with their default settings; use the object property tools on the returned
	 * paths to configure them, then Run Post Processing. For a registered step the path returned is
	 * its settings object, because that is where its settings live.
	 *
	 * @param DefinitionPath     Content path of the definition.
	 * @param PipelineClassNames Class names in the order they should run. Empty clears the stage.
	 * @return The created step objects' paths, for the object property tools.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Post")
	static TArray<FString> SetPostPipelines(
		const FString& DefinitionPath, const TArray<FString>& PipelineClassNames);

	/**
	 * Move one post-processing step to another position in the chain, keeping it as it is.
	 *
	 * Set Post Pipelines rebuilds the whole chain from fresh steps with default settings; this moves the
	 * step itself, with its settings and its runs. A move the chain would refuse to run - a step that
	 * works on geometry placed after one that makes an asset - is refused with the reason. The Post
	 * stage goes stale, because order changes what the chain produces; every output is kept.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param FromIndex Zero-based position of the step to move.
	 * @param ToIndex Zero-based position it should end up at.
	 * @return The chain's step names in their new order.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Post")
	static TArray<FString> MovePostStep(const FString& DefinitionPath, int32 FromIndex, int32 ToIndex);

	/**
	 * The pivot rows of a definition's Part Pivots step: one per part of the last run, with the preset that
	 * was used (Auto rows show what Auto chose), the offset, whether it is the main part, where the part sits
	 * in the assembly (cm) and its static mesh. Placing every mesh at its AssembledLocation, unrotated, rebuilds
	 * the object. Empty before the first run. Refused when the definition has no Part Pivots step - add one
	 * with Set Post Pipelines ("MeshPartPivotsPipeline").
	 *
	 * @param DefinitionPath Content path of the definition.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Post")
	static TArray<FMeshPartPivot> ListPartPivots(const FString& DefinitionPath);

	/**
	 * Set one part's pivot on the definition's Part Pivots step, and switch the step to Per part so the row is
	 * used. In "Same as main part" mode, setting the main part's row keeps that mode and moves the shared pivot.
	 * Takes effect the next time the step runs (Run Post Processing with its index); nothing is re-imported now.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param PartName The part's name as List Part Pivots gives it - the node name in the scene file.
	 * @param Preset Center, Bottom, Top, an edge (BackEdge, FrontEdge, LeftEdge, RightEdge for the top edge;
	 * BackEdgeBottom ... RightEdgeBottom for the bottom edge, where a lid hinges), a corner such as TopBackLeft,
	 * Origin, SameAsMain, or Auto. Front is +X, Left is -Y.
	 * @param Offset Centimetres added after the preset, in the assembled object's space.
	 * @return The rows as they now stand.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Post")
	static TArray<FMeshPartPivot> SetPartPivot(const FString& DefinitionPath, const FString& PartName,
		EMeshPartPivotPreset Preset, FVector Offset);

	/**
	 * Regenerate and save the Content Browser thumbnail of every Mesh Definition under a folder.
	 *
	 * A definition's tile shows its newest mesh, or its main image before anything is made. Use this
	 * after a batch of definitions was made or changed outside a normal save, or to repair tiles saved
	 * empty. Loads each definition and what it shows, so a folder of heavy meshes takes a while, and
	 * saves every definition it touches.
	 *
	 * @param Folder Content folder to search recursively, e.g. "/Game/_Generated/Mesh/Definitions". Empty is /Game.
	 * @return One line: how many were drawn, how many have nothing to show yet, and which rendered empty.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Definitions")
	static FString RebuildDefinitionThumbnails(const FString& Folder);

	/**
	 * Import a glTF already on disk, finished the same way a generated one is.
	 *
	 * No provider and no generation - use this for a mesh somebody already has, from a web tool, a
	 * scan, or a colleague. It gets the same collision, lightmap UVs, Nanite decision, scale and
	 * pivot as anything MeshForge generates.
	 *
	 * @param AbsoluteFilePath A .glb or .gltf on disk. Anything else is refused.
	 * @param AssetName Name for the static mesh. Empty takes the file's own name.
	 * @param Finish How to finish it - collision, lightmap UVs, Nanite, scale, pivot.
	 * @return What the import produced, including anything that succeeded imperfectly.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Import")
	static FMeshImportOutcome ImportMeshFile(
		const FString& AbsoluteFilePath,
		const FString& AssetName,
		const FMeshFinishSettings& Finish);

	// ---------------------------------------------------------------------------------------------
	// Pipelines and pictures
	//
	// A pipeline is a C++ class rather than an asset to look up, so setting one instances it onto
	// the definition. These tools create and wire; they do not configure. Set Pipeline hands back
	// the object's path, and its settings are then written with the generic object property tools -
	// mirroring every vendor's fields into typed signatures here would rot the moment one of them
	// adds a setting, and the reflected options are already published in the result.
	// ---------------------------------------------------------------------------------------------

	/**
	 * Every pipeline class a stage could be set to, with what it costs and what it can be told.
	 *
	 * Call this before Set Pipeline. The two image pipelines differ by where the work happens and
	 * who pays - free on this machine's GPU against credits on somebody's account - and that is not
	 * recoverable from a class name.
	 *
	 * @param Kind Which stage. Image, Refine, Mesh or Post.
	 * @return The pipelines of that kind, in display-name order.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Pipelines")
	static TArray<FMeshPipelineInfo> ListPipelines(EMeshPipelineKind Kind);

	/**
	 * Every part splitter the "Split into Parts" post step can use, and whether each can run now.
	 *
	 * Call this before adding or configuring Split into Parts (class MeshSplitPartsPipeline). Set the
	 * step's Provider to an Id from here, or leave it empty for the automatic choice; its Options then
	 * take the OptionsClass named here. A splitter whose Accepts is OwnTakesOnly (Meshy) splits only its
	 * own generated takes and uploads nothing; AnyMesh ones (Tripo, Lux3D) upload a mesh they do not hold,
	 * which needs the step's bApproveUpload. Every run needs bApproveCreditSpend.
	 *
	 * @return One entry per registered splitter, available or not, with the reason when not.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Post")
	static TArray<FMeshPartSplitterInfo> ListPartSplitters();

	// ---------------------------------------------------------------------------------------------
	// Workflows
	// ---------------------------------------------------------------------------------------------

	/**
	 * Every Mesh Workflow in the project: a reusable setup of which stages a definition uses and what
	 * they run.
	 *
	 * Call this before setting a definition up by hand - a workflow that already does the job sets the
	 * stage switches, pipelines and post steps in one call.
	 *
	 * @param PathFilter Content path to search under. Empty searches everything, plugin content included.
	 * @return One entry per workflow, with what it needs that this project lacks.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Workflows")
	static TArray<FMeshWorkflowInfo> ListMeshWorkflows(const FString& PathFilter);

	/**
	 * Set a definition up from a Mesh Workflow: its stage switches, pipelines, post steps and, where the
	 * workflow says so, finish settings are copied in. The prompt, pictures, Source Mesh, takes and
	 * outputs are kept. Reapplying the same workflow keeps the history of post steps that are unchanged.
	 *
	 * Configure the copied pipelines afterwards with the object property tools; Get Mesh Definition's
	 * workflow changes then lists what differs from the workflow.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param WorkflowPath Content path of the workflow, from List Mesh Workflows.
	 * @return Slots that could not be filled - a preset from a plugin not installed. Empty when complete.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Workflows")
	static TArray<FString> ApplyMeshWorkflow(const FString& DefinitionPath, const FString& WorkflowPath);

	/**
	 * Switch one of a definition's stages on or off.
	 *
	 * A stage that is off is not part of the definition: every tool refuses it, and editing its pipeline
	 * marks nothing stale. Turn Concept off when the pictures come from elsewhere, Mesh off to work on a
	 * Source Mesh, Import off to file takes without importing them.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param Stage Which stage.
	 * @param bEnabled On or off.
	 * @return The definition as it now stands.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Workflows")
	static FMeshDefInfo SetStageEnabled(const FString& DefinitionPath, EMeshStage Stage, bool bEnabled);

	/**
	 * Save a definition's setup as a new Mesh Workflow: its stage switches, a copy of every pipeline and
	 * post step, and its import settings. The definition is recorded as coming from it.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param AssetPath Where the workflow goes, e.g. "/Game/_Generated/Mesh/Workflows/WF_Garment". Must not exist.
	 * @return The workflow's content path.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Workflows")
	static FString SaveDefinitionAsWorkflow(const FString& DefinitionPath, const FString& AssetPath);

	/**
	 * Put a pipeline on one of a definition's stages, replacing whatever was there.
	 *
	 * Marks the stages after it stale without discarding what they produced.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param Stage Which stage to set. Only Concept and Mesh take a single pipeline.
	 * @param PipelineClassName A ClassName from List Pipelines. Empty clears the stage.
	 * @return The created object's path, for the object property tools. Empty when cleared.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Pipelines")
	static FString SetPipeline(const FString& DefinitionPath, EMeshStage Stage, const FString& PipelineClassName);

	/**
	 * Draw a reference image for a definition, through its concept pipeline.
	 *
	 * **This is the largest quality lever in the pipeline, and on a hosted pipeline it spends.** The
	 * same prompt through a free local model and through a hosted one produced a smooth blob and a
	 * crate with legible stencilled lettering. Read the pipeline's Cost before calling.
	 *
	 * Every picture becomes a texture asset and is added to the definition's gallery; the newest
	 * becomes the main image. Completes when the picture has been drawn and ingested, which is
	 * fifteen seconds to two minutes.
	 *
	 * @param DefinitionPath Content path of the definition. It needs a prompt and a concept pipeline.
	 * @return The picture that was drawn.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Pipelines")
	static UToolCallAsyncResultMeshImage* DrawConceptImage(const FString& DefinitionPath);

	/**
	 * Every picture a definition holds, and which of them its generator is shown.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @return The gallery, in the order the panel shows it.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Pipelines")
	static TArray<FMeshImageInfo> ListDefinitionImages(const FString& DefinitionPath);

	/**
	 * Choose which pictures the mesh generator is shown.
	 *
	 * **Extra views are worth being sceptical of.** They were tried three ways and each made the
	 * reconstruction measurably worse than the single picture it came from: a model fuses
	 * contradictory evidence rather than averaging it. Send them only when they are a genuine orbit
	 * of one object, and check MaxExtraViews in the result - a single-view generator drops them.
	 *
	 * @param DefinitionPath Content path of the definition.
	 * @param MainImagePath Content path of a texture in the definition's gallery. Empty leaves it.
	 * @param ExtraViewPaths Up to three more angles. An empty array clears them.
	 * @return What the generator will now be shown, or why the change was refused.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Pipelines")
	static FMeshImageSelection ChooseImages(
		const FString& DefinitionPath,
		const FString& MainImagePath,
		const TArray<FString>& ExtraViewPaths);

	/**
	 * What MeshForge is doing right now, and what it recently finished.
	 *
	 * Drawing and generating both return before the work is done, so this is how to tell a job that
	 * is still running from one that failed. A finished job stays listed for a while.
	 *
	 * @return Running jobs first, then the most recently finished.
	 */
	UFUNCTION(meta = (AICallable), Category = "MeshForge|Generation")
	static TArray<FMeshForgeJob> ListJobs();

};
