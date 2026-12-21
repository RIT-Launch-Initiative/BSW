# The MS56XX library ships its own src/main.cpp, which defines a second
# setup()/loop() and breaks the build. Leave that one file out of the build.
Import("env")


def skip_ms56xx_main(node):
    path = node.srcnode().get_path().replace("\\", "/")
    if path.endswith("MS56XX/src/main.cpp"):
        return None
    return node


env.AddBuildMiddleware(skip_ms56xx_main, "*main.cpp")
