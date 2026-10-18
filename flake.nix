{
  description = "TFX 3View — Linux port (SDL2 + OpenGL ES 2.0)";
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };
  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let pkgs = import nixpkgs { inherit system; }; in {
        packages.default = pkgs.stdenv.mkDerivation {
          pname = "tfx3view";
          version = "0.1.0";
          src = ./.;
          nativeBuildInputs = with pkgs; [ cmake pkg-config ];
          buildInputs = with pkgs; [ sdl2 libGL libglvnd ];
          cmakeFlags = [ "-DTFX3VIEW_BUILD_3VIEW=ON" ];
          meta = with pkgs.lib; {
            description = "Viewer for DID TFX/EF2000/ADF/TAW .3 shape files (Linux SDL/GLES2)";
            homepage = "http://krishty.com/taw/3view_en";
            license = licenses.free;
            platforms = platforms.linux;
          };
        };
        devShells.default = pkgs.mkShell {
          inputsFrom = [ self.packages.${system}.default ];
          packages = with pkgs; [ cmake pkg-config gdb clang-tools ];
        };
      });
}
