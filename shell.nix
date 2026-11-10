# Build qTox on Linux with CMake. Pass `--arg c-toxcore PATH` to use a local
# checkout.
{
  c-toxcore ? builtins.fetchGit {
    url = "https://github.com/iphydf/c-toxcore";
    ref = "refs/heads/array-params";
    submodules = true;
  },
}:
let
  # The QML build needs everything the Widgets build needs.
  qtox = import ./default.nix { inherit c-toxcore; ui = "qml"; };
in
qtox.pkgs.mkShell {
  inputsFrom = [ qtox ];
  packages = [ qtox.pkgs.ninja ];
}
