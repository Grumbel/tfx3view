{
  description = "TFX 3View / TFXplorer — Linux port (SDL2 + OpenGL ES 2.0)";
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };
  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = import nixpkgs { inherit system; };
        tfx3view = pkgs.stdenv.mkDerivation {
          pname = "tfx3view";
          version = "0.1.0";
          src = ./.;
          nativeBuildInputs = with pkgs; [ cmake pkg-config ];
          buildInputs = with pkgs; [ SDL2 libGL libglvnd ];
          cmakeFlags = [
            "-DTFX3VIEW_BUILD_3VIEW=ON"
            "-DTFX3VIEW_BUILD_TFXPLORER=ON"
          ];
          meta = with pkgs.lib; {
            description = "Viewer and world explorer for DID TFX/EF2000/ADF/TAW (Linux SDL/GLES2)";
            homepage = "http://krishty.com/taw/3view_en";
            license = licenses.free;
            platforms = platforms.linux;
          };
        };
      in {
        packages.default = tfx3view;
        packages.tfx3view = tfx3view;

        apps.default = {
          type = "app";
          program = "${tfx3view}/bin/3view";
        };
        apps."3view" = {
          type = "app";
          program = "${tfx3view}/bin/3view";
        };
        apps.tfxplorer = {
          type = "app";
          program = "${tfx3view}/bin/tfxplorer";
        };
        apps.tfxdat = {
          type = "app";
          program = "${tfx3view}/bin/tfxdat";
        };

        devShells.default = pkgs.mkShell {
          inputsFrom = [ tfx3view ];
          packages = with pkgs; [ cmake pkg-config gdb clang-tools ];
        };
      });
}
