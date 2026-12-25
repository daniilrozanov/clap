{
  description = "clap — C++26 command-line argument parser";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs }:
    let
      systems = [ "aarch64-linux" "x86_64-linux" ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
      pkgsFor = system: nixpkgs.legacyPackages.${system};

      mkClap = pkgs: { withTests ? false, withDocs ? false }:
        pkgs.stdenv.mkDerivation {
          pname = "clap";
          version = "0.1.0";

          src = pkgs.lib.cleanSourceWith {
            src = ./.;
            filter = path: type:
              let
                base = baseNameOf path;
              in
              !(builtins.elem base [ "build" ".direnv" "result" ]);
          };

          nativeBuildInputs = with pkgs; [
            cmake
            ninja
          ] ++ pkgs.lib.optionals withDocs [
            doxygen
            doxygen-awesome-css
          ];

          # Catch2 is a test-only dependency: it is absent from packages.default.
          buildInputs = pkgs.lib.optional withTests pkgs.catch2_3;

          cmakeFlags = [
            "-DCLAP_BUILD_TESTS=${if withTests then "ON" else "OFF"}"
            "-DCLAP_BUILD_DOCS=${if withDocs then "ON" else "OFF"}"
          ];

          doCheck = withTests;

          meta = with pkgs.lib; {
            description = "C++26 command-line argument parser";
            platforms = platforms.linux;
          };
        };
    in
    {
      devShells = forAllSystems (system:
        let
          pkgs = pkgsFor system;
        in
        {
          default = pkgs.mkShell {
            packages = with pkgs; [
              cmake
              ninja
              gcc
              clang
              clang-tools
              catch2_3
              gdb
            ];

            shellHook = ''
              export CC="${pkgs.gcc}/bin/gcc"
              export CXX="${pkgs.gcc}/bin/g++"
              export CTEST_PARALLEL_LEVEL="''${CTEST_PARALLEL_LEVEL-4}"
              echo "clap dev shell: $($CXX --version | head -n1)"
            '';
          };
        });

      packages = forAllSystems (system: {
        default = mkClap (pkgsFor system) { };
        docs = mkClap (pkgsFor system) { withDocs = true; };
      });

      checks = forAllSystems (system: {
        tests = mkClap (pkgsFor system) { withTests = true; };
      });
    };
}
