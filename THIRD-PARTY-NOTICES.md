# Third-party notices

ISO Recorder itself is released under the MIT License (`LICENSE`, in the packages `LICENSE.txt`). The Windows
packages (installer and ZIP) also contain third-party libraries. They keep their own licences, summarised here. This file
is informational; the licence texts are the authoritative terms.

All third-party libraries are separate DLL files, taken unmodified from the official distributions listed below. The
program links to them dynamically, so you may replace any of them with your own compatible build.

## Where the licence texts are

In the program folder (also inside the ZIP):

| Folder | Contents |
|---|---|
| `licenses\` | GNU LGPL 3.0, GNU GPL 3.0 and GCC Runtime Library Exception texts |
| `licenses\qt\` | GNU LGPL 3.0 and GNU GPL 3.0 texts, and Qt's software bill of materials (SPDX) with the notices of the code included in Qt |
| `licenses\gstreamer\<component>\` | licence files of every library from the GStreamer distribution, including FFmpeg and dav1d |
| `licenses\gstreamer\versions.txt` | versions of those components |

## Main components

| Component | Version | Licence | Source code |
|---|---|---|---|
| **Qt** (Core, Gui, Widgets, Network, Svg and plugins) | 6.10.3 | [LGPL 3.0](licenses/LGPL-3.0.txt) | <https://download.qt.io/official_releases/qt/6.10/6.10.3/submodules/> |
| **GStreamer** (core, libraries and plugins) | 1.28.9 | LGPL 2.0 / 2.1 or later; some plugins MPL 2.0, MIT or BSD | <https://gstreamer.freedesktop.org/src/> |
| **FFmpeg** libraries (avcodec, avformat, avfilter, avutil, swscale, swresample) | 7.1 | LGPL 2.1 or later; built without GPL and non-free parts | <https://ffmpeg.org/releases/ffmpeg-7.1.tar.xz> |
| **dav1d** | 1.4.1 | BSD 2-Clause | <https://code.videolan.org/videolan/dav1d> |
| **libltc** (LTC decoder, `ltc-11.dll`) | 1.3.2 | LGPL 3.0 | <https://github.com/x42/libltc/releases/tag/v1.3.2> |
| **GStreamer NDI plugin** (gst-plugins-rs) | 0.15.4 | MPL 2.0 | <https://gitlab.freedesktop.org/gstreamer/gst-plugins-rs> |

GStreamer, FFmpeg and the libraries below come from the official GStreamer 1.28.9 build for Windows. The build recipes
and patches used for it are in Cerbero: <https://gitlab.freedesktop.org/gstreamer/cerbero/-/tree/1.28.9>. FFmpeg is
built there with the Meson port: <https://gitlab.freedesktop.org/gstreamer/meson-ports/ffmpeg>.

Qt includes third-party code of its own; see <https://doc.qt.io/qt-6/licenses-used-in-qt.html> and the SPDX files in
`licenses\qt\`.

## Other libraries from the GStreamer distribution

Among others: GLib, GTK, Pango, cairo, librsvg, libsoup and json-glib (LGPL or MPL), OpenSSL (Apache 2.0), SRT
(MPL 2.0), libnice (LGPL 2.1 or MPL 1.1), OpenH264, SVT-AV1, libvpx, Opus, Vorbis, Theora and FLAC (BSD style), LAME and
mpg123 (LGPL), opencore-amr and VisualOn AAC (Apache 2.0). The folder `licenses\gstreamer\` has the exact terms of each.
Some of them need the GCC runtime libraries (`libgcc_s_seh-1.dll`, `libstdc++-6.dll`), which are under the GNU GPL 3.0
with the GCC Runtime Library Exception 3.1 (`licenses\GPL-3.0.txt`, `licenses\GCC-Runtime-Exception-3.1.txt`), and
`libwinpthread-1.dll` (`licenses\gstreamer\mingw-runtime\`).

The GPL plugins and libraries of that distribution (x264, x265, a52dec, DTS and DVD support) are **not** included in the
packages.

## Microsoft components

The Visual C++ runtime libraries (`msvcp140*.dll`, `vcruntime140*.dll`, `concrt140.dll`, `vccorlib140.dll`) and the DirectX Shader Compiler (`dxcompiler.dll`,
`dxil.dll`) are redistributable components of Microsoft, under Microsoft's licence terms.

## Companion module

`isorecorder-<version>.0.tgz` is released under the MIT License.

## Not included, trademarks

The NDI runtime is not part of the packages; install it separately to use NDI inputs and outputs. NDI® is a registered
trademark of Vizrt NDI AB. Other names are products or trademarks of their owners.

Decoding and encoding formats such as H.264, H.265 and AAC may be subject to patents in some countries; the software
licences above do not grant patent licences beyond what they state. The OpenH264 library in these packages is the one
built by the GStreamer project: the patent licence that Cisco offers for its own OpenH264 binaries does not cover it.
