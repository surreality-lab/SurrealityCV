#!/usr/bin/env python3
import os, sys, subprocess, argparse, pathlib, shutil
import platform

ROOT = pathlib.Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
DEPS  = ROOT / "_deps"
UNITY = ROOT / "unity" / "edu.pitt.surreality.surrealitycv" / "Runtime" / "Plugins"

OPENCV_REPO = "https://github.com/opencv/opencv.git"
OPENCV_TAG  = "4.12.0"
OPENCV_BASE_LIST = ["core","imgproc","calib3d","objdetect"]

def run(cmd, cwd=None, env=None):
    print(">>", " ".join(str(x) for x in cmd))
    subprocess.check_call(cmd, cwd=cwd, env=env or os.environ.copy())

def ensure_opencv_for_xr(platform_key: str):
    bdir = DEPS / f"opencv-{platform_key}"
    idir = bdir / "install"
    libdir_candidates = [idir / "lib", idir / "Lib"]
    bindir_candidates = [idir / "bin", idir / "Bin"]

    if any(p.exists() for p in libdir_candidates + bindir_candidates):
        print(f"[OK] OpenCV already built for {platform_key}")
        return idir

    src = DEPS / "opencv-src"
    if not src.exists():
        run(["git", "clone", "--depth", "1", "--branch", OPENCV_TAG, OPENCV_REPO, str(src)])

    bdir.mkdir(parents=True, exist_ok=True)

    # Start from a conservative, mobile-friendly base (static, no tests/apps/OpenCL)
    common_defs = [
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_INSTALL_PREFIX={idir}",
        "-DBUILD_opencv_world=OFF",
        f"-DBUILD_LIST={','.join(OPENCV_BASE_LIST)}",
        "-DBUILD_opencv_apps=OFF",
        "-DBUILD_TESTS=OFF", "-DBUILD_PERF_TESTS=OFF", "-DBUILD_EXAMPLES=OFF",
        "-DOPENCV_FORCE_3RDPARTY_BUILD=ON",
        "-DBUILD_JPEG=ON", "-DBUILD_PNG=ON",
        "-DBUILD_ZLIB=ON",
        "-DWITH_JASPER=OFF", "-DWITH_OPENJPEG=OFF", "-DWITH_WEBP=OFF",
        "-DBUILD_opencv_dnn=OFF",
        "-DWITH_PROTOBUF=OFF", "-DBUILD_PROTOBUF=OFF",
        "-DBUILD_opencv_gapi=OFF", "-DWITH_ADE=OFF", "-DBUILD_ADE=OFF",
        "-DWITH_ITT=OFF"
    ]

    gen, defs = [], []

    if platform_key == "visionos":
        gen = ["-G", "Ninja"]
        defs = [
            "-DPLATFORM=VISIONOS",
            f"-DCMAKE_TOOLCHAIN_FILE={ROOT}/cmake/Toolchain-visionOS.cmake",
            "-DCMAKE_OSX_SYSROOT=visionOS",
            "-DCMAKE_OSX_ARCHITECTURES=arm64",
            "-DIOS=ON",

            "-DBUILD_SHARED_LIBS=OFF",

            "-DBUILD_opencv_highgui=OFF",
            "-DBUILD_opencv_videoio=OFF",
            "-DWITH_COCOA=OFF", "-DWITH_QT=OFF", "-DWITH_AVFOUNDATION=OFF",

            "-DBUILD_opencv_imgcodecs=OFF",
            "-DWITH_PNG=OFF",  "-DBUILD_PNG=OFF",
            "-DWITH_JPEG=OFF", "-DBUILD_JPEG=OFF",
            "-DWITH_TIFF=OFF", "-DBUILD_TIFF=OFF",
            "-DWITH_OPENEXR=OFF", "-DBUILD_OPENEXR=OFF",
            "-DWITH_OPENJPEG=OFF", "-DBUILD_OPENJPEG=OFF",
            "-DWITH_WEBP=OFF", "-DBUILD_WEBP=OFF",
            "-DBUILD_ZLIB=OFF",
        ]
    elif platform_key == "hololens":
        # UWP ARM64; keep GUI/video OFF on HoloLens (no windowing; camera handled elsewhere)
        gen = ["-G", "Visual Studio 17 2022", "-A", "ARM64"]
        defs = [
            "-DCMAKE_SYSTEM_NAME=WindowsStore",
            "-DCMAKE_SYSTEM_VERSION=10.0",
            "-DBUILD_SHARED_LIBS=ON"
            "-DBUILD_opencv_highgui=OFF",
            "-DBUILD_opencv_videoio=OFF",
            "-DWITH_MSMF=OFF", "-DWITH_VFW=OFF", "-DWITH_QT=OFF",
            "-DWITH_TIFF=OFF", "-DBUILD_TIFF=OFF",
            "-DWITH_OPENEXR=OFF", "-DBUILD_OPENEXR=OFF",
            "-DWITH_OPENJPEG=OFF", "-DBUILD_OPENJPEG=OFF",
            "-DWITH_WEBP=OFF", "-DBUILD_WEBP=OFF",
        ]
    elif platform_key == "quest":
        ndk = os.environ.get("ANDROID_NDK_HOME") or os.environ.get("ANDROID_NDK_ROOT")
        if not ndk:
            raise RuntimeError("ANDROID_NDK_HOME or ANDROID_NDK_ROOT must be set for Quest builds.")
        gen = ["-G", "Ninja"]
        defs = [
            f"-DCMAKE_TOOLCHAIN_FILE={ndk}/build/cmake/android.toolchain.cmake",
            "-DANDROID_ABI=arm64-v8a",
            "-DANDROID_PLATFORM=android-29",
            "-DANDROID_STL=c++_shared",
            "-DBUILD_SHARED_LIBS=ON",
            "-DBUILD_opencv_highgui=OFF",
            "-DBUILD_opencv_videoio=OFF",
            "-DWITH_QT=OFF", "-DWITH_GTK=OFF",
            "-DWITH_TIFF=OFF", "-DBUILD_TIFF=OFF",
            "-DWITH_OPENEXR=OFF", "-DBUILD_OPENEXR=OFF",
            "-DWITH_OPENJPEG=OFF", "-DBUILD_OPENJPEG=OFF",
            "-DWITH_WEBP=OFF", "-DBUILD_WEBP=OFF",
            "-DWITH_ANDROID_MEDIANDK=OFF",
        ]
    else:
        raise RuntimeError("ensure_opencv_for_xr only supports visionOS, HoloLens, and Quest.")

    run(["cmake", *gen, str(src), *common_defs, *defs], cwd=bdir)
    run(["cmake", "--build", ".", "--config", "Release"], cwd=bdir)
    run(["cmake", "--install", ".", "--config", "Release"], cwd=bdir)
    return idir

def combine_static_archives(archives, output_path: pathlib.Path):
    """
    Merges the symbols from multiple .a archives into a single .a archive using libtool or ar
    """
    output_path.parent.mkdir(parents=True, exist_ok=True)
    if sys.platform == "darwin":
        run(["libtool", "-static", "-o", str(output_path), *map(str, archives)])
        run(["ranlib", str(output_path)])
    else:
        run(["ar", "crs", str(output_path), *map(str, archives)])

def copy_to_unity(platform_key: str, built_paths):
    if platform_key == "visionos":
        outdir = UNITY / "visionOS"
    elif platform_key == "hololens":
        outdir = UNITY / "WSA" / "ARM64"
    elif platform_key == "quest":
        outdir = UNITY / "Android" / "arm64-v8a"
    elif platform.system() == "Darwin":
        outdir = UNITY / "macOS"
    elif platform.system() == "Windows":
        outdir = UNITY / "x86_64" / "Windows"
    else:
        outdir = UNITY / "x86_64" / "Linux"

    outdir.mkdir(parents=True, exist_ok=True)
    if isinstance(built_paths, (list, tuple, set)):
        for p in built_paths:
            shutil.copy2(p, outdir / pathlib.Path(p).name)
            print(f"[OK] Copied {pathlib.Path(p).name} -> {outdir}")
    else:
        shutil.copy2(built_paths, outdir / pathlib.Path(built_paths).name)
        print(f"[OK] Copied {pathlib.Path(built_paths).name} -> {outdir}")

def _gather_opencv_bins(install_root: pathlib.Path):
    """
    Returns a list of OpenCV runtime binaries (DLLs and PDBs if present) from an OpenCV install.
    Works with case variations of 'bin'/'Bin'.
    """
    outs = []
    bin_dir = install_root / "ARM64" / "vc17" / "bin"
    if not bin_dir.exists():
        bin_dir = install_root / "ARM64" / "vc17" / "Bin"
    if not bin_dir.exists():
        return outs

    # Typical names like opencv_core412.dll, opencv_imgproc412.dll, etc.
    for patt in ["opencv_*.dll", "opencv*.dll"]:
        outs.extend(bin_dir.glob(patt))
    # Optional PDBs for debugging (ignore if not found)
    for dll in list(outs):
        pdb = dll.with_suffix(".pdb")
        if pdb.exists():
            outs.append(pdb)
    # De-dup
    return sorted(set(outs))

def build_project(platform_key: str, debug=False):
    # Check for HL2 Debug config (seems to break)
    if platform_key == "hololens" and debug:
        print("[ERROR] Building in Debug mode is not currently supported on HoloLens 2. Please build in release mode.")
        return

    if debug:
        bdir = BUILD / (platform_key + "-debug")
    else:
        bdir = BUILD / platform_key
    bdir.mkdir(parents=True, exist_ok=True)

    base_defs = [
        f"-DSUR_PLATFORM={platform_key.upper()}"
    ]
    if debug:
        base_defs.append("-DCMAKE_BUILD_TYPE=Debug")
    else:
        base_defs.append("-DCMAKE_BUILD_TYPE=Release")

    opencv_dir_arg = None
    opencv_install = None

    if platform_key == "visionos":
        opencv_install = ensure_opencv_for_xr(platform_key)
        ocv_cmake_dir = opencv_install / "lib" / "cmake" / "opencv4"
        if not ocv_cmake_dir.exists():
            ocv_cmake_dir = opencv_install / "Lib" / "cmake" / "opencv4"
        opencv_dir_arg = f"-DOpenCV_DIR={ocv_cmake_dir}"
        
        gen = ["-G", "Ninja"]
        defs = [
            f"-DCMAKE_TOOLCHAIN_FILE={ROOT}/cmake/Toolchain-visionOS.cmake",
            "-DPLATFORM=VISIONOS",
            "-DBUILD_SHARED_LIBS=OFF"
        ]
    elif platform_key == "hololens":
        opencv_install = ensure_opencv_for_xr(platform_key)
        ocv_cmake_dir = opencv_install / "ARM64" / "vc17" / "lib"
        if not ocv_cmake_dir.exists():
            ocv_cmake_dir = opencv_install / "ARM64" / "vc17" / "Lib"
        opencv_dir_arg = f"-DOpenCV_DIR={ocv_cmake_dir}"
        # Use VS generator for UWP ARM64
        gen = ["-G", "Visual Studio 17 2022", "-A", "ARM64"]
        defs = [
            "-DCMAKE_SYSTEM_NAME=WindowsStore",
            "-DCMAKE_SYSTEM_VERSION=10.0",
            "-DBUILD_SHARED_LIBS=ON"
        ]
    elif platform_key == "quest":
        opencv_install = ensure_opencv_for_xr(platform_key)
        ocv_cmake_dir = opencv_install / "lib" / "cmake" / "opencv4"
        opencv_dir_arg = f"-DOpenCV_DIR={ocv_cmake_dir}"
        gen = ["-G", "Ninja"]
        defs = [
            f"-DCMAKE_TOOLCHAIN_FILE={ROOT}/cmake/Toolchain-Android.cmake",
            "-DANDROID_ABI=arm64-v8a",
            "-DANDROID_PLATFORM=android-29",
            "-DANDROID_STL=c++_shared",
            "-DBUILD_SHARED_LIBS=ON",
        ]
    else:
        gen = ["-G", "Ninja"]
        defs = [
            "-DBUILD_SHARED_LIBS=ON"
        ]

    cmake_cmd = ["cmake", *gen, str(ROOT), *base_defs, *defs]
    if opencv_dir_arg:
        cmake_cmd.append(opencv_dir_arg)
    
    run(cmake_cmd, cwd=bdir)
    if debug:
        run(["cmake", "--build", ".", "--config", "Debug"], cwd=bdir)
    else:
        run(["cmake", "--build", ".", "--config", "Release"], cwd=bdir)

    # Collect and deliver to Unity
    if platform_key == "visionos":
        scv = next(bdir.glob("**/libSurrealityCV.a"))

        install_lib = (BUILD.parent / "_deps" / f"opencv-{platform_key}" / "install")
        libdir = install_lib / "lib"
        if not libdir.exists():
            libdir = install_lib / "Lib"
        ocv_archives = sorted(libdir.glob("libopencv_*.a"))
        # We don't want to try to link the combined archive to itself!
        ocv_archives = [p for p in ocv_archives if p.name != "libopencv_combined.a"]

        combined = libdir / "libopencv_combined.a"
        if combined.exists():
            combined.unlink()
        combine_static_archives(ocv_archives, combined)

        copy_to_unity(platform_key, [scv, combined])
    elif platform_key == "hololens":
        candidates = list(bdir.glob("**/Release/SurrealityCV.dll"))
        target = candidates[0] if candidates else next(bdir.glob("**/SurrealityCV.dll"))
        # Grab the PDB if exists (makes debugging much easier)
        maybe_pdb = target.with_suffix(".pdb")
        outs = [target]
        if maybe_pdb.exists():
            outs.append(maybe_pdb)

        if opencv_install is None:
            opencv_install = BUILD.parent / "_deps" / f"opencv-{platform_key}" / "install"
        ocv_bins = _gather_opencv_bins(opencv_install)
        if not ocv_bins:
            print("[WARN] No OpenCV DLLs found in install/bin; ensure OpenCV built shared for HoloLens.")

        copy_to_unity(platform_key, outs + ocv_bins)
    elif platform_key == "quest":
        scv = next(bdir.glob("**/libSurrealityCV.so"))
        if opencv_install is None:
            opencv_install = BUILD.parent / "_deps" / f"opencv-{platform_key}" / "install"
        ocv_libs = sorted((opencv_install / "lib").glob("libopencv_*.so"))
        # libc++_shared.so ships from the NDK; Unity packages it automatically when the
        # plugin requests c++_shared, so we don't redistribute it here.
        copy_to_unity(platform_key, [scv, *ocv_libs])
    else:
        sysname = platform.system()
        if sysname == "Darwin":
            target = next(bdir.glob("**/libSurrealityCV.dylib"))
        elif sysname == "Windows":
            target = next(bdir.glob("**/SurrealityCV.dll"))
        else:
            target = next(bdir.glob("**/libSurrealityCV.so"))
        copy_to_unity(platform_key, target)
        

def main():
    ap = argparse.ArgumentParser(description="Build SurrealityCV + OpenCV and copy to Unity.")
    ap.add_argument("--debug", "-d", action="store_true", help="Build the library in debug mode")
    ap.add_argument("platform", choices=["desktop", "visionos", "hololens", "quest"])
    args = ap.parse_args()
    build_project(args.platform, args.debug)

if __name__ == "__main__":
    sys.exit(main())