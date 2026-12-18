# toolchain

The build maps this folder as drive T:. Folders by origin:

| Folder | Toolset | What it is |
|---|---|---|
| `VS6SP5/VC98/Bin` | vc6-sp5 | Visual C++ 6.0 SP5 compiler 12.00.8804 (back end 12.00.8966) |
| `VS6SP5/VC98` | vc6-sp5-libs | Visual C++ 6.0 SP5 headers and libraries |
| `VS6/VC98` | vc6-pp | Visual C++ 6.0 SP5 + Processor Pack (back end 13.00.9044) |
| `VC6RTM/VC98` | vc6-rtm | Visual C++ 6.0 RTM 12.00.8168 (VS6 disc 1) |
| `linknat` | link-8447 | LINK.EXE 6.00.8447 and its DLLs |
| `sp3` | vc6-sp3 | Visual Studio 6.0 Service Pack 3 disc (with its MFC folders for the Korean Beta SetUp.exe) |
| `VC6SP4` | vc6-sp4 | Visual Studio 6.0 Service Pack 4 disc (compiler 12.00.8799) |
| `VC6SP6\VC98\Bin` | vc6-sp6 | Visual Studio 6.0 Service Pack 6 compiler |
| `VC6SP6` | vc6-sp6-crt | Visual Studio 6.0 Service Pack 6 LIBC.LIB/LIBCP.LIB |
| `PSDK2003/include` | psdk-2003 | Platform SDK February 2003 (5.2.3790.0) headers |
| `PSDK2003/lib` | rotp-libs | Platform SDK Feb 2003 import libs (Romance of the Package) |
| `DX9/lib` | rotp-libs | DirectX 9.0 SDK Summer 2004 dxguid.lib (Romance of the Package) |
| `DXSDK` | dx81-sdk | DirectX 8.1 SDK headers and libraries |
| `DX8/lib` | dx80-sdk | DirectX 8.0 SDK libraries |
| `mssdk/lib` | dx7-sdk | DirectX 7.0/7.0a SDK libraries |
| `mssdk/include` | dx7-sdk | DirectX 7.0/7.0a SDK headers |

`NMAKE.EXE` is filed under each folder it comes in; it runs the build, but no release lists it ("-" in `tools/kit/toolchain.txt`):

| Folder | NMAKE.EXE |
|---|---|
| `VC6RTM/VC98/Bin` | VS6 CD1 copy, 6.00.8168 (SHA-1 `571d88428d88e2e124194450d07c9a7b612e45df`) |
| `VS6/VC98/Bin` | installed copy, 6.00.8168, bound imports (SHA-1 `8c792c38ff4523401639855f5c2a03e5b9367284`) |
| `VS6SP5/VC98/Bin` | installed copy, 6.00.8168, bound imports (SHA-1 `8c792c38ff4523401639855f5c2a03e5b9367284`) |
