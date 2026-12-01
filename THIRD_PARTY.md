# Third-party notices

Project-authored source and documentation are licensed under the BSD 3-Clause
License in [`LICENSE`](LICENSE). The components and adapted work identified
below retain their respective copyright notices and license terms.

ReXGlue supplies the downloaded code generator and the source-built modular
runtime, platform services, and Xenos drivers. It is derived in part from
Xenia. N3 pins stable ReXGlue v0.12.0 at:

- https://github.com/rexglue/rexglue-sdk/tree/80d48f47ea2e68a5edcc8aec8ba758d8de07fefe
- https://github.com/rexglue/rexglue-sdk/blob/80d48f47ea2e68a5edcc8aec8ba758d8de07fefe/LICENSE
- https://github.com/xenia-project/xenia

The project's disc extractor implements the XDVDFS structure documented by
Xenia's disc image reader. ReXGlue's own dependency notices remain applicable to
downloaded libraries and any future packaged binary distribution.

Since v0.12.0 the `rexglue` code-generator executable includes the GNU binutils
PowerPC disassembler and is distributed under GPL-2.0-or-later. N3 uses that
executable only as a build tool; it is not part of N3 runtime packages.

N3 applies a small, tracked patch set under `tools/rexglue/patches/`: Vulkan
presentation uses swapchain-image semaphores with an idle barrier during
swapchain retirement; settings with an accepted-value list are validated and
offered as a choice whatever their type; capped host presentation can repeat
the latest game frame; the earlier spatial FSR1 presentation path is
adapted to the stable D3D12 and Vulkan presenters; and Vulkan with VSync uses
mailbox or FIFO presentation, never the tearing immediate mode. The raw physical GPU view
fix, deferred numeric settings edits, and Vulkan-Headers/VMA source pinning
that earlier N3 patches carried are part of ReXGlue v0.12.0 itself.

The six generated D3D12 and Vulkan FSR1 shader headers are preserved from
ReXGlue commit `b025c4a8fdb2abb9f3779de9b340bd06c4c3c103`, the parent before
upstream removed that path. They implement AMD FidelityFX Super Resolution 1
EASU and RCAS. FSR1 is distributed under AMD's MIT terms; the complete notice
is in `LICENSES/AMD-FidelityFX-FSR1.txt` and is included in runtime and
corresponding-source packages. No separate temporal FidelityFX runtime, modern
FidelityFX SDK, NVIDIA Streamline/NGX component, or DLSS binary is included.

ReXGlue v0.12.0 pins Vulkan-Headers at
`9fbc2a782ee3f8a4db64e7d991e23da75e893f44` and Vulkan Memory Allocator at
`0f1a757da579831283413295cc7f3b47eb521c77` as submodules. Their upstream notices
and licences are preserved in the corresponding-source archive and packaged
license tree.

`resources/gamecontrollerdb.txt` is the community SDL_GameControllerDB at
commit `e0e7f132d331019eea12ca1a9c4172f15de2fc22`
(https://github.com/mdqinc/SDL_GameControllerDB), SHA-256
`0ed3f6b0d4eee170fb63e6ad6901bc6587418fbd5ba99a691284a7daeec7effb`. It is
copied beside `n3.exe`, where ReXGlue's `hid.sdl.mappings_file` default reads
it, and supplies SDL gamepad mappings for controllers SDL does not know. It is
distributed under the zlib license in `LICENSES/SDL_GameControllerDB.txt`.

Bootstrap downloads official LLVM, CMake, Ninja, and Microsoft development tools.
Their respective licences apply. The pinned portable Microsoft-tool downloader
is by mmozeiko: https://gist.github.com/mmozeiko/7f3162ec2988e81e56d5c4e22cde9977.

LostOdysseyRecomp and UnleashedRecomp were consulted as architectural references;
their source is not included here. The GPL Donelys N3 fork was consulted for
language/voice behavior, and pgr4-native for renderer architecture; none of
their code, branding, or artwork is included. Original Ninety-Nine Nights
material is not included in the tracked project or release asset files.

The offline loose-file mod stager and its tests were adapted from the user's
MIT-licensed N3-ReGPU project at commit
`c03c26e7b80851a391ffb5f19bbc499c0f84fb5c`. Its immutable-extraction,
deterministic-load-order, copy-on-override, and path-safety model was retained
while defaults and launch integration were adapted for this repository. The
complete notice is in `LICENSES/N3-ReGPU.txt`. No N3-ReGPU generated game code,
runtime, renderer, or original game data is included.

## Binary releases

Current development builds the complete matched modular ReXGlue 0.11 runtime
from the exact stable source plus the tracked patches. D3D12 is the Windows
default; Vulkan and null drivers are also supplied. Spatial AMD FSR1
presentation is available on D3D12 and Vulkan. Third-party components
include SDL3, FFmpeg, libmspack, spdlog, simde, xxHash, toml++, Dear ImGui,
CLI11, Tracy, glslang, Vulkan-Headers, Vulkan Memory Allocator, and small
vendored utility libraries. Their notices, including notices embedded in source
headers, are preserved under `licenses/` in the package. This software is based
in part on the work of the Independent JPEG Group.

FFmpeg and libmspack contain LGPL components. Each release supplies a separate
corresponding-source archive containing the SDK, every submodule, the extra
pinned Vulkan dependencies, N3's patches and integration scripts, original
build scripts, and license texts. The SDK's CMake files specify the codec
sources and configuration. `SOURCE-MANIFEST.json` records upstream URLs, commit
IDs, and source archive checksums. Compatible rebuilt modular `rex*.dll`
libraries may replace the supplied DLLs. Reverse engineering for debugging
modifications to LGPL components is permitted. The N3 project source is
available at the corresponding release tag; building translated game code
requires a matching executable from a disc.

Application-local Microsoft Visual C++ release x64 runtime DLLs are included from
the official Microsoft redistributable archive. Microsoft retains their rights;
see the package notice and [Microsoft's redistribution documentation](https://learn.microsoft.com/cpp/windows/redistributing-visual-cpp-files).
