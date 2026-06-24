{
  description = "wqerror";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
  };

  outputs =
    { nixpkgs, ... }:
    let
      supportedSystems = [
        "x86_64-linux"
        "aarch64-linux"
        "x86_64-darwin"
        "aarch64-darwin"
      ];
      forEachSystem = nixpkgs.lib.genAttrs supportedSystems;
    in
    {
      devShells = forEachSystem (
        system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          llvm = pkgs.llvmPackages_latest;
        in
        {
          default = pkgs.mkShell.override { stdenv = llvm.libcxxStdenv; } {
            packages = [
              pkgs.xmake
              pkgs.ninja
              llvm.clang-tools
              llvm.libcxx
              llvm.libcxx.dev
              llvm.libcxxClang
            ];

            shellHook = ''
              export CC=clang
              export CXX=clang++

              export LLVM_SDK_PATH="${llvm.clang}"
              export LIBCXX_MODULES_PATH="${llvm.libcxxClang}"

              echo ${llvm.libcxx}
            '';
          };
        }
      );
    };
}
