#!/bin/sh
# The instruments' schemes as pictures: web/schemes/*.svg, taken out of the cheatsheet (their one source), each with its own colours and
# ground, for the website's classics section and the README. Docker only.
#   tools/schemes.sh
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$ROOT/web/schemes"
MSYS_NO_PATHCONV=1 docker run --rm -v "$ROOT:/m" -w /m debian:bookworm-slim perl -e '
  local $/; open F, "<:raw", "web/cheatsheet.html" or die; my $h = <F>;
  my $css = "rect{fill:none;stroke:#e8e6e1;stroke-width:1}rect.a{stroke:#c8ff00;stroke-width:1.4}rect.d{stroke:#3b3a38}rect.bg{fill:#0b0b0b;stroke:none}text{fill:#e8e6e1;font:700 7px ui-monospace,Menlo,Consolas,monospace;text-anchor:middle;dominant-baseline:central}text.name{fill:#c8ff00;text-anchor:end}text.s{fill:#a3a19c;font-weight:400;font-size:5.5px}line,path{stroke:#7d7b77;fill:none;stroke-width:1;marker-end:url(#ar)}.d{stroke-dasharray:2 1.5}.n{marker-end:none}marker path{fill:#7d7b77;stroke:none;marker-end:none}";
  for my $n ("Mutter", "Stier", "Kiesel", "Mops", "Nebel") {
    $h =~ m{<svg class="sf" viewBox="0 0 220 60" role="img" aria-label="$n signal flow">(.*?)</svg>}s or die $n;
    open O, ">:raw", "web/schemes/" . lc($n) . ".svg";
    print O qq{<svg xmlns="http://www.w3.org/2000/svg" viewBox="-6 -8 232 76" width="928" height="304" role="img" aria-label="$n: signal flow"><style>$css</style><defs><marker id="ar" viewBox="0 0 6 6" refX="5.5" refY="3" markerWidth="5" markerHeight="5" orient="auto"><path d="M0,0 L6,3 L0,6 z"/></marker></defs><rect class="bg" x="-6" y="-8" width="232" height="76"/>$1<text class="name" x="222" y="-1">@{[uc $n]}</text></svg>\n};
    close O; print "web/schemes/", lc($n), ".svg\n"; }'
