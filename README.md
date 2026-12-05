# Bulletcaster

Exploring limitation of the raycasting by redesigning id tech zero engine.

## Running

Requires CMake 3.20+, a C compiler, git and a Vulkan-capable GPU.

Shaders are compiled to SPIR-V at build time with `glslc` or `glslangValidator`
if one is installed (Vulkan SDK, `glslang` / `shaderc` packages); otherwise
glslang is fetched and built automatically.

```sh
make              # build
make run          # build and run
make release      # release build
make run-release  # release build and run
make clean        # clean build files
make distclean    # remove build directories
```

## Debug keybinds
| Bind | Value                    |
|------|--------------------------|
| F3   | Toggle metrics           |
| F4   | Toggle depth buffer view |

## Dev log

Design and development notes could be find here [docs/devlog.md](docs/devlog.md).

## References

Learning resources behind the project are listed in [REFERENCES.md](REFERENCES.md).
