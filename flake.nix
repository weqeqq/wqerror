{
  description = "Nix flake for the wqerror C++23 error handling library";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs = {
    self,
    nixpkgs,
  }: let
    lib = nixpkgs.lib;
    systems = [
      "x86_64-linux"
      "aarch64-linux"
      "x86_64-darwin"
      "aarch64-darwin"
    ];

    forAllSystems = f:
      lib.genAttrs systems (system:
        f {
          inherit system;
          pkgs = import nixpkgs {inherit system;};
        });

    source = lib.fileset.toSource {
      root = ./.;
      fileset = lib.fileset.unions [
        ./headers
        ./meson.build
        ./meson.options
        ./subprojects/gtest.wrap
        ./tests
      ];
    };

    mkWqerror = pkgs: {enableTests ? false}:
      pkgs.stdenv.mkDerivation {
        pname = "wqerror";
        version = "0.1.0";

        src = source;
        strictDeps = true;

        nativeBuildInputs = with pkgs; [
          meson
          ninja
          pkg-config
        ];

        buildInputs = lib.optionals enableTests [pkgs.gtest];

        mesonFlags = [
          "-Dinstall=enabled"
          "-Dtests=${
            if enableTests
            then "enabled"
            else "disabled"
          }"
        ];

        doCheck = enableTests;
        checkPhase = lib.optionalString enableTests ''
          runHook preCheck
          meson test --print-errorlogs
          runHook postCheck
        '';

        meta = {
          description = "Structured error primitives and terminal rendering for C++23";
          platforms = lib.platforms.unix;
        };
      };
  in {
    overlays.default = final: prev: {
      wqerror = mkWqerror final {};
    };

    packages = forAllSystems ({pkgs, ...}: {
      default = mkWqerror pkgs {};
      wqerror = mkWqerror pkgs {};
    });

    checks = forAllSystems ({
      pkgs,
      system,
    }: {
      default = self.packages.${system}.default;
      tests = mkWqerror pkgs {enableTests = true;};
    });

    devShells = forAllSystems ({pkgs, ...}: {
      default = pkgs.mkShell {
        packages = with pkgs; [
          stdenv.cc
          meson
          ninja
          pkg-config
          gtest
          clang-tools
          alejandra
        ];
      };
    });

    formatter = forAllSystems ({pkgs, ...}: pkgs.alejandra);
  };
}
