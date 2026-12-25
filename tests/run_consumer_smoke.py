import argparse
import os
import shutil
import subprocess
import sys


def run(command):
    result = subprocess.run(command, capture_output=True, text=True, errors="replace")
    if result.stdout:
        sys.stdout.buffer.write(result.stdout.encode("utf-8", errors="replace"))
    if result.stderr:
        sys.stderr.buffer.write(result.stderr.encode("utf-8", errors="replace"))
    if result.returncode != 0:
        raise RuntimeError(f"Command failed ({result.returncode}): {command}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--main-binary-dir", required=True)
    parser.add_argument("--install-prefix", required=True)
    parser.add_argument("--consumer-source-dir", required=True)
    parser.add_argument("--consumer-binary-dir", required=True)
    parser.add_argument("--consumer-prefix-path", required=True)
    parser.add_argument("--generator", required=True)
    parser.add_argument("--build-config", required=True)
    parser.add_argument("--c-compiler", required=True)
    parser.add_argument("--cxx-compiler", required=True)
    parser.add_argument("--rc-compiler", required=True)
    parser.add_argument("--make-program", required=True)
    parser.add_argument("--sdk-dir", required=True)
    parser.add_argument("--vcvars")
    parser.add_argument("--executable-suffix", required=True)
    parser.add_argument("--lib-var", required=True)
    parser.add_argument("--lib-value", required=True)
    parser.add_argument("--qml-import-dir", required=True)
    args = parser.parse_args()
    sdk_root = os.path.dirname(os.path.dirname(args.sdk_dir))
    sdk_version = os.path.basename(args.sdk_dir)

    for path in (args.install_prefix, args.consumer_binary_dir):
        shutil.rmtree(path, ignore_errors=True)

    run([
        os.environ["CMAKE_COMMAND"], "--install", args.main_binary_dir,
        "--prefix", args.install_prefix, "--config", args.build_config,
    ])

    configure = (
        f'"{os.environ["CMAKE_COMMAND"]}" -S "{args.consumer_source_dir}" '
        f'-B "{args.consumer_binary_dir}" -G "{args.generator}" '
        f'-DCMAKE_BUILD_TYPE="{args.build_config}" '
        f'-DCMAKE_PREFIX_PATH="{args.consumer_prefix_path}" '
        f'-DCMAKE_C_COMPILER="{args.c_compiler}" '
        f'-DCMAKE_CXX_COMPILER="{args.cxx_compiler}" '
        f'-DCMAKE_RC_COMPILER="{args.rc_compiler}" '
        f'-DCMAKE_MT="{args.sdk_dir}/x64/mt.exe" '
        f'-DCMAKE_MAKE_PROGRAM="{args.make_program}" '
        f'-DCMAKE_EXE_LINKER_FLAGS="/LIBPATH:\\"{sdk_root}/lib/{sdk_version}/ucrt/x64\\" /LIBPATH:\\"{sdk_root}/lib/{sdk_version}/um/x64\\"" '
        f'-DCMAKE_CXX_FLAGS="/external:I\\"{sdk_root}/include/{sdk_version}/ucrt\\" /external:I\\"{sdk_root}/include/{sdk_version}/um\\" /external:I\\"{sdk_root}/include/{sdk_version}/shared\\""'
    )
    if args.vcvars:
        configure = f'cmd /c call "{args.vcvars}" >NUL && {configure}'
    else:
        configure = configure.replace(os.environ["CMAKE_COMMAND"], "cmake", 1)
    run(configure)

    build = f'"{os.environ["CMAKE_COMMAND"]}" --build "{args.consumer_binary_dir}" --config "{args.build_config}"'
    if args.vcvars:
        build = f'cmd /c call "{args.vcvars}" >NUL && {build}'
    else:
        build = build.replace(os.environ["CMAKE_COMMAND"], "cmake", 1)
    run(build)

    env = os.environ.copy()
    env["QT_QPA_PLATFORM"] = "offscreen"
    env["QML2_IMPORT_PATH"] = args.qml_import_dir
    env[args.lib_var] = args.lib_value
    run([
        os.environ["CMAKE_COMMAND"], "-E", "env",
        f"QT_QPA_PLATFORM={env['QT_QPA_PLATFORM']}",
        f"QML2_IMPORT_PATH={env['QML2_IMPORT_PATH']}",
        f"{args.lib_var}={env[args.lib_var]}",
        f"{args.consumer_binary_dir}/consumerApp{args.executable_suffix}",
    ])


if __name__ == "__main__":
    os.environ.setdefault("CMAKE_COMMAND", "cmake")
    main()
