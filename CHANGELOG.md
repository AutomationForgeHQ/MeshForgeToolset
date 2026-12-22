# MeshForgeToolset

Every released version of MeshForgeToolset, newest first. A release publishes **one** section of this
file — the one whose heading matches its tag — as its release notes; for an `open` plugin those
notes are posted to Discord `#releases` automatically. Write for someone who installs the plugin,
not for the commit log.

Headings are `## <x.y.z> — <date>`. Use `Added` / `Changed` / `Fixed` / `Compatibility` /
`Known issues`, only the ones that apply.

## 0.3.3 — 2026-12-22

### Added
- **List Part Pivots** and **Set Part Pivot.** Read a definition's Part Pivots rows - each part's preset,
  offset, mesh and assembled location - and set one part's pivot by name, which switches the step to Per
  part so the next run uses it. Lid hinges use the bottom-edge presets (`BackEdgeBottom` and the like).
- **List Part Splitters.** Tells an agent which providers MeshForge's Split into Parts step can use
  right now, what each accepts and costs, and why one is unavailable.

### Fixed
- A packaged game from a Blueprint-only project with this plugin enabled no longer stops at start with
  "The missing dependency is ToolsetRegistry": the agent-tools dependency is now limited to the editor.

### Compatibility
- Needs MeshForge 0.3.5 or newer. Update both together.

## 0.3.2 — 2026-12-01

### Compatibility
- Rebuilt for MeshForge 0.3.4, whose public headers changed. Needs MeshForge 0.3.4; update the two
  together.

## 0.3.1 — 2026-10-04

### Changed
- Copyright and licence notices now name Bojan Andrejek / MetaWorx LLC. It is still Apache 2.0, and nothing about how you may use it changed.

## 0.3.0 — 2026-09-21

### Added
- Move Post Step moves one post-processing step to another position, keeping its settings and runs, and
  refuses an order the chain could not run. Set Post Pipelines rebuilds the chain with default settings.
- List Mesh Workflows, Apply Mesh Workflow, Set Stage Enabled and Save Definition As Workflow. A
  definition's description now carries its stage switches, the workflow it came from and what has
  changed since.
- Rebuild Definition Thumbnails regenerates and saves the Content Browser thumbnail of every Mesh
  Definition under a folder.
- Send Interactive Step Command works a step a person finishes, such as sculpting a garment in the
  editor, one command at a time and without a mouse or keyboard. `help` lists the step's commands;
  Edit in Blender takes none. It also works the Garment Studio on a garment fit step: send `open` first.

### Changed
- Get Mesh Definition reports `imagePrompt` and `meshPrompt`: the words the concept pipeline draws from
  and the words the mesh stage sends. Each pipeline keeps its own prompt - set it with the object
  property tools as `Prompt` on the pipeline Set Pipeline returned. Create Mesh Definition's `prompt` is
  the brief every image and mesh pipeline set afterwards starts from; switching a stage's pipeline keeps
  its prompt.
- The version this toolset reports to an agent is now read from the plugin's own
  descriptor rather than repeated in C++, so it can no longer answer a number the
  installed package does not carry.
- List Pipelines with kind Post includes post steps other plugins registered, by id, and Set Post
  Pipelines accepts those ids. For a registered step it returns the settings object's path.
- List Post Inputs describes starting a step from another step's run: `InputSource` `StepOutput`
  with `InputStepId` and `InputTakeId`, empty to follow the latest run.
- List Post Inputs lists the Mesh stage's finished takes too, under step `Mesh stage`, with no asset
  and the stepId that names that stage. Point a step at one the same way; an empty `InputTakeId`
  follows the take selected in the Takes tab.

### Compatibility
- Needs MeshForge 0.3.0 or later.

## 0.2.2 — 2026-09-08
- Packaging fix: the release now carries everything the register allows. `BuildPlugin`'s filter excludes `Config/` and every `public_extra` path, so earlier zips shipped without them.
- `GetToolsetVersion()` answers this plugin's real version; it had drifted from the descriptor.

## 0.2.1 — 2026-09-07
- Version-only bump. `v0.2.0` was already tagged while the plugin was still closed-source; a tag
  can't be reused, so going `open` the same day needed a fresh patch version to release under.
  No code or feature change from 0.2.0.

## 0.2.0 — 2026-09-07
- Repointed Docs/Support URLs at kovati.dev (superseded again the same day by the distribution flip to `open` with a GitHub mirror).
- Added the tool surface for independent post-step execution with selectable saved inputs (`ListPostInputs`, alongside `RunPostProcessing`'s per-step `stepIndex`).
- Merged SurfaceForge (PR #4).

## 0.1.0 — 2026-09-01
- Initial release: provider discovery, mesh-definition authoring, generation and import tools, built alongside MeshForge's own first release.
- Added agent tools for the panel's newer work (pipeline selection, concept drawing) so the panel and the agent surface quote the same price and cover the same actions.
- Added post-processing tools; noted in the same release that this set (three of five members at the time) shipped with only the core open.
