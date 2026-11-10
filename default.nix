# Build qTox with `nix-build` and run `result/bin/qtox`. Pass `--arg c-toxcore
# PATH` to use a local toxcore checkout, and `--argstr ui qml` for the QML user
# interface.
{
  c-toxcore ? builtins.fetchGit {
    url = "https://github.com/iphydf/c-toxcore";
    ref = "refs/heads/array-params";
    submodules = true;
  },
  ui ? "widgets",
}:
let
  inherit (import ((c-toxcore.outPath or c-toxcore) + "/other/android") { }) pkgs toxcore-desktop;
  inherit (pkgs) lib;
in
# Take the nixpkgs package, but build this checkout with toxcore from c-toxcore.
(pkgs.qtox.override { libtoxcore = toxcore-desktop; }).overrideAttrs (old: {
  version = "dev";
  # Leave out build directories. Building must not change the source.
  src = lib.cleanSourceWith {
    src = lib.cleanSource ./.;
    filter = path: _: !(lib.hasPrefix "_build" (baseNameOf path));
  };
  buildInputs = old.buildInputs ++ lib.optionals (ui == "qml") [
    pkgs.qt6.qtdeclarative
    pkgs.qt6.qtremoteobjects
  ];
  # Without git, CMake calls the version "Nightly".
  cmakeFlags = [
    "-DTIMESTAMP=1"
    "-DQTOX_UI=${ui}"
  ];
  passthru = (old.passthru or { }) // { inherit pkgs; };
})
