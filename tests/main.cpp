#include <catch2/catch_session.hpp>

// Needed for --llvm=y builds on Windows
// xmake's catch2 package only adds /subsystem:console under MSVC, not clang-cl
int main(int argc, char* argv[]) { return Catch::Session().run(argc, argv); }
