# MuckeFM – für Claude Code

Lies zuerst `HANDOFF.md`: Stand, Aufbau, Build, Veröffentlichung, Regeln und offene Punkte.

Kurz:
- Antworten an den Benutzer auf Deutsch (er schreibt Schweizerdeutsch, informell). Code, Kommentare und Doku in der Sprache, in der die Datei schon geschrieben ist.
- Fune-Änderungen in `build/fune-src` (eigenes git) committen, dann `tools/fune-src.sh export` → `patches/fune/`.
- Nie ein `EMU=1`-Image ausliefern. Keine Markennamen in der UI. Sample-Packs nicht committen. Fune-Logo nicht verwenden.
- Vor dem Ausliefern: Tests (ctest in build/fune-src), `tools/build-web.sh`, Prüfsumme in `docs/RELEASE-<VERSION>.md` (jedes Release zählt `VERSION` hoch, docs/VERSIONS.md), dann main und gh-pages. Danach alle Verbreitungskanäle auf den Stand des Firmware Hubs bringen (HANDOFF.md §3, Texte vorher zeigen).
- Das FM-1 hängt am Computer: Konsole über USB-Seriell bzw. den MCP-Server in `mcp/` (Befehle in HANDOFF.md §7). Vor Änderungen am Gerät (Songs überschreiben, Firmware flashen) den Benutzer fragen.
