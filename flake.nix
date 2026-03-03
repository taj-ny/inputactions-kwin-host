{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    inputactions = {
      url = "github:taj-ny/inputactions2";
      inputs.nixpkgs.follows = "nixpkgs";
    };
  };

  outputs = { inputactions, nixpkgs, ... }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in
    {
      packages.${system} = rec {
        default = pkgs.kdePackages.callPackage ./nix/package.nix { inputactions = inputactions.packages.${system}.default; };
        inputactions = default;
      };
    };
}
