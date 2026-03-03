{
  cmake,
  extra-cmake-modules,
  inputactions,
  kwin,
  qttools,
  stdenv,
  wrapQtAppsHook,
  ...
}:

stdenv.mkDerivation {
  pname = "inputactions-kwin-host";
  version = "1.0.0";

  src = ./..;

  nativeBuildInputs = [
    cmake
    extra-cmake-modules
    wrapQtAppsHook
  ];

  buildInputs = [
    inputactions
    kwin
    qttools
  ];
}
