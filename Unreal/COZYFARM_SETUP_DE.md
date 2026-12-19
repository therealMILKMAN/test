# CozyFarm-Traktor mit der vorhandenen Fahrsteuerung verwenden

Die Steuerungs- und Bodenlogik bleibt in `AOffeneWeiteTractor`. Nur Bulldog **0** (der erste, normalerweise per `E` gewählte) lädt das CozyFarm-Szenen-Blueprint. Bulldog **1** behält das bisherige Prototyp-Modell und die Sämaschinen-Steuerung. Die Auswahl geschieht erst, nachdem das Spiel den Fahrzeugen ihre Nummern zugewiesen hat. Mit **E** kann man aus jedem der beiden Bulldogs wieder aussteigen; Einstieg und HUD-Hinweis verwenden dieselbe ursprüngliche Reichweite von 4,5 m.

Das Spiel lädt das Szenen-Blueprint mit diesem Asset-Pfad:

`/Game/CozyFarmTraktor/BP_CozyFarmRig`

## Einmalige Vorbereitung in Unreal Editor

1. Öffne das gespeicherte Level `Test_Traktor`.
2. Wähle im Outliner `RootNode` und dessen importierte Hierarchie (`Tractor_Root` und `Trailer_Root`) aus. Nutze bei Bedarf im Outliner-Kontextmenü **Direkte Children auswählen** für die untergeordneten Ebenen.
3. Öffne oben im Level-Editor **Blueprints** → **Auswahl in Blueprint-Klasse umwandeln**.
4. Wähle **Child Actors** als Umwandlungsmethode und speichere das Blueprint im Ordner `CozyFarmTraktor` exakt als `BP_CozyFarmRig`.
5. Das Spiel blendet `Trailer`-Teile beim Fahren aus, behält die vorhandene Egge/Sämaschine und animiert importierte Rad- und Lenkgelenke. Der bestehende Material-Override am `Tractor_Body` sollte beim Umwandeln mit übernommen werden.
6. Speichere das Level und das Blueprint. Öffne das C++-Projekt erneut und lasse Unreal 5.9 die Module bauen.

Ohne `BP_CozyFarmRig` bleibt automatisch das bisherige Block-Traktormodell sichtbar. Das importierte Asset wird nicht in dieser Quellcode-Änderung mitgeliefert; es bleibt im Projektordner `Content/CozyFarmTraktor`.

Hinweis: Diese Integration wurde statisch geprüft, aber mangels Unreal Editor/Build-Tool hier nicht kompiliert oder im Spiel getestet.
