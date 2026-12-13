{
  description = "C++ Template flake";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";
  };

  outputs = { nixpkgs, ... }:
    let
        pkgs = nixpkgs.legacyPackages.x86_64-linux;
        llvm = pkgs.llvmPackages_23;
    in {
        devShells.x86_64-linux.default = pkgs.mkShell {
            hardeningDisable = [ "fortify" ]; # Prevents warning: _FORTIFY_SOURCE requires compiling with optimization (-O)
            packages = [
                pkgs.xmake pkgs.git pkgs.cmake pkgs.unzip pkgs.valgrind pkgs.mold
                llvm.clang-tools llvm.clang llvm.bintools llvm.llvm
            ];
        };
    };
}