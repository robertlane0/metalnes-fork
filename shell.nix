{ pkgs ? import <nixpkgs> { } }:

pkgs.mkShell {
  nativeBuildInputs = with pkgs; [
    cmake
    pkg-config
    gnumake
  ];

  buildInputs = with pkgs; [
    SDL2
    glew
    libGL
  ];
}
