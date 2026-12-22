<!-- kovati:header -->
<p align="center"><a href="https://kovati.dev/tools/meshforge/"><img src="https://raw.githubusercontent.com/AutomationForgeHQ/.github/main/profile/assets/meshforge.jpg" width="100%" alt="MeshForge, part of Kovati" /></a></p>

<p align="center"><b>Agent toolset for MeshForge</b> · Part of <a href="https://kovati.dev"><b>Kovati</b></a>, production tools for Unreal games · <a href="https://kovati.dev/worldbuilding/">Worldbuilding</a><br />
<a href="https://kovati.dev/tools/meshforge/">Product page</a> · <a href="https://docs.kovati.dev">Documentation</a> · <a href="https://kovati.dev/download/">Install with the Kovati Hub</a> · <a href="https://kovati.dev/discord">Discord</a></p>
<!-- /kovati:header -->

# MeshForge Toolset

Exposes [MeshForge](https://github.com/AutomationForgeHQ/MeshForge) to agents through the Unreal toolset registry.

<!-- forge:version -->**Version 0.3.3. Experimental.**<!-- /forge:version -->

Needs MeshForge 0.3.5 or newer. Update both together.

An adapter and nothing more. Every tool forwards to MeshForge, which owns the pipeline;
deleting this plugin changes nothing about how MeshForge behaves.

## Why it is a separate plugin

`ToolsetRegistry` and `ModelContextProtocol` are Experimental engine plugins. Folding the adapter
into MeshForge would make MeshForge refuse to load in any project where they are switched off,
which breaks its "drops into any UE 5.8 project" goal.

It depends on `ToolsetRegistry`, not `ModelContextProtocol` — MCP is one transport reading that
registry, and coupling to it would be backwards.

## The tools

| | |
|---|---|
| `ListMeshProviders` | What is installed, what each can do, and whether it can generate right now. **Call this first** — providers differ in whether they accept text at all. |
| `ListMeshDefinitions` / `GetMeshDefinition` | Find definitions and read their state. |
| `CreateMeshDefinition` | Author one. Does not generate. |
| `SetMeshControl` / `SetMeshFinishSettings` | Change how it generates, and how it is finished. |
| `EstimateMeshGeneration` | What a batch would cost, before spending it. |
| `GenerateMeshes` | The call that spends. Returns when every definition has finished or failed. |
| `ImportMeshCandidate` | Import a different take than the one chosen automatically. |
| `RefinishMesh` | Re-apply collision, scale, pivot, Nanite and lightmap UVs. Free. |
| `ImportMeshFile` | Import a `.glb`/`.gltf` already on disk — a web tool, a scan, a colleague's file — finished the same way a generated mesh is. |
| `ListPipelines` | Every pipeline class a stage could be set to, with what it costs and what it can be told. Call before `SetPipeline`. |
| `ListPartSplitters` | Every part splitter the Split into Parts step can use (Meshy, Tripo, Lux3D with MeshForgeCloud): id, whether it is available and why not, what it accepts, its cost and its settings class. Set the step's `Provider` to one of the ids. |
| `SetPipeline` | Put a pipeline on one of a definition's stages, replacing whatever was there. Marks later stages stale without discarding what they produced. |
| `DrawConceptImage` | Draw a reference image through a definition's concept pipeline. The largest quality lever in the pipeline, and spends on a hosted pipeline. |
| `ListDefinitionImages` | Every picture a definition holds, and which of them its generator is shown. |
| `ChooseImages` | Choose the main image and up to three extra views the mesh generator is shown. |
| `RunPostProcessing` | Run a definition's post-processing chain (or one step of it), then re-import what comes out. The call that spends on a metered Post step. |
| `ListPostInputs` | List saved post outputs, including older takes predating per-step history, so another input can be selected. |
| `SendInteractiveStepCommand` | Work a step a person finishes - sculpting a garment in the editor - one command at a time. `help` lists a step's commands. |
| `SetPostPipelines` | Set a definition's whole post-processing chain, in order, replacing whatever was there — order is the meaning. |
| `MovePostStep` | Move one post step to another position, keeping its settings and runs. Refuses an order the chain could not run. |
| `ListPartPivots` | The rows of a definition's Part Pivots step: each part's preset, offset, static mesh and location in the assembly, and which part is the main one. Empty before the first run. |
| `SetPartPivot` | Set one part's pivot by name: a preset such as `BackEdgeBottom` for a lid, and an offset in centimetres. Switches the step to Per part, except when it moves the main part's pivot in Same as main part. Used the next time the step runs. |
| `ListMeshWorkflows` | Every Mesh Workflow: which stages it uses, its post steps, and what it needs that this project lacks. Call before setting a definition up by hand. |
| `ApplyMeshWorkflow` | Copy a workflow's stage switches, pipelines and post chain into a definition. Keeps the prompt, pictures, takes and the outputs of unchanged post steps. |
| `SetStageEnabled` | Switch one of a definition's five stages on or off. |
| `SaveDefinitionAsWorkflow` | Save a definition's setup as a new workflow asset. |
| `RebuildDefinitionThumbnails` | Regenerate and save the Content Browser thumbnail of every definition under a folder. |
| `ListJobs` | What MeshForge is doing right now, and what it recently finished. |

Signatures are the schema: parameters and returns are `USTRUCT`s and enums rather than JSON
strings, so the registry publishes something an agent can fill in without guessing field names, and
the doc comments become the descriptions it reads.

Failures raise a script error rather than returning an ok/error envelope, and every message names
the tool to call next.

## Deliberately absent

- **No tool writes a credential.** An agent that can spend somebody's API budget should not also be
  able to store the key that pays for it. Entering a key is a human action, performed once.
- **No tool deletes a generated asset.** A mesh that took a minute of GPU time should be deleted by
  a person in the Content Browser.

Both are design decisions rather than omissions.

## The skill

`UMeshForgeSkill` carries what no signature can say: which provider can take a prompt, what a
generated mesh is like before it is finished, and which changes are free. Native skills are
discovered automatically — there is nothing to register.
