# ControllerRemapper
# Controller Remapper

Narzędzie dla systemu Windows (C++20) do zmiany przypisania przycisków kontrolerów
Xbox i PlayStation 5 w grach na PC, np. gdy któryś przycisk jest uszkodzony
albo układ sterowania jest niewygodny.

> **Status: wczesny prototyp.** Gotowy jest rdzeń logiki mapowania (z testami)
> oraz kod odczytu kontrolera. Przekazywanie zmodyfikowanego wejścia do gry
> **nie jest jeszcze zaimplementowane**, więc program na razie niczego w grach nie zmienia.

## Motywacja

Przykładowy scenariusz: w kontrolerze Xbox One uszkodzony jest przycisk R3
(kliknięcie prawego drążka), a gra (Marvel's Spider-Man Remastered na PC)
go wymaga. Rozwiązaniem ma być przypisanie jego funkcji do D-pad Right.

## Jak to ma działać

Projekt składa się z dwóch współpracujących aplikacji i wspólnego modułu logiki:

1. **Controller Mapper** *(planowany)*: interfejs graficzny do tworzenia
   i zarządzania profilami mapowania.
2. **Game Input Bridge**: odczytuje wejście z fizycznego kontrolera, stosuje
   wybrany profil i ma przekazywać zmodyfikowane wejście do gry
   (planowo przez wirtualny kontroler).
3. **MappingCore**: wspólna logika mapowania, modele danych i walidacja.

Zapisanie profilu JSON samo w sobie nie zmienia sterowania w grze. Potrzebny jest
mechanizm, który przekaże grze zmodyfikowane wejście. To główne ryzyko techniczne
projektu i kolejny etap prac.

## Format profilu

Profile są zwykłymi plikami JSON, więc łatwo je edytować i udostępniać:

```json
{
  "schemaVersion": 1,
  "game": "Marvel's Spider-Man Remastered",
  "controller": "Xbox",
  "mappings": [
    { "input": "DPadRight", "output": "RightStickClick", "enabled": true }
  ]
}
```

`input` to fizyczny przycisk naciskany przez użytkownika, a `output` to przycisk,
który ma "zobaczyć" gra. Pole `enabled` jest opcjonalne (domyślnie `true`).

Dostępne nazwy przycisków: `A`, `B`, `X`, `Y`, `LeftBumper`, `RightBumper`,
`LeftStickClick`, `RightStickClick`, `Back`, `Start`, `Guide`, `DPadUp`,
`DPadDown`, `DPadLeft`, `DPadRight`. Przyciski kontrolera PS5 mają te same nazwy
logiczne (Cross = A, Circle = B, Square = X, Triangle = Y, L1/R1 = Bumper,
L3/R3 = StickClick, Create = Back, Options = Start, PS = Guide).

## Stan prac

| Element | Status |
|---|---|
| MappingCore: modele, silnik mapowania, walidacja, odczyt i zapis JSON | Gotowe, 22 testy jednostkowe przechodzą (MSVC, Visual Studio) |
| Odczyt kontrolera Xbox / PS5 przez SDL3 | Zaimplementowane, w trakcie weryfikacji na sprzęcie |
| Game Input Bridge: podgląd w konsoli "fizyczny przycisk, co widzi gra" | Zaimplementowane, w trakcie weryfikacji na sprzęcie |
| Wirtualny kontroler (przekazywanie wejścia do gry) | Nie rozpoczęte |
| Stany przycisków (wciśnięty, przytrzymany, zwolniony) | Nie rozpoczęte |
| Controller Mapper (GUI, Qt 6) | Nie rozpoczęte |
| Kombinacje przycisków, wiele profili na grę | Planowane |

## Silnik mapowania

`MappingEngine` przekształca stan fizycznego kontrolera w stan widziany przez grę:

- przycisk będący wejściem aktywnej reguły jest "konsumowany" (gra nie widzi
  jego oryginalnej funkcji),
- jeśli wejście reguły jest wciśnięte, wyjście reguły jest wciśnięte,
- wszystkie reguły liczone są z tego samego stanu fizycznego, więc zamiana
  `A <-> B` działa poprawnie,
- nieprzypisane przyciski przechodzą bez zmian.

`ProfileValidator` wykrywa m.in. przypisanie przycisku do samego siebie,
zdublowane aktywne wejścia i nieobsługiwaną wersję schematu.

## Struktura projektu

```text
core/    MappingCore: logika mapowania, bez zależności od sprzętu
input/   odczyt kontrolera (SDL3) za interfejsem IInputProvider
apps/    GameInputBridge (prototyp); ControllerMapper (planowany)
tests/   testy jednostkowe (GoogleTest)
```


## Technologie

C++20, CMake, SDL3 (odczyt kontrolerów), nlohmann/json (profile),
GoogleTest (testy).

## Znane ograniczenia

- Obsługiwane są tylko przyciski cyfrowe (bez triggerów analogowych i drążków).
- Brak wyjścia do gry: sam profil JSON niczego w grze nie zmienia.
- Na razie tylko Windows.
- Przy kilku podłączonych kontrolerach używany jest pierwszy znaleziony.
