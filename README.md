# WaveFonts 0.3.2

WaveFonts je Qt 6 aplikacija za pregled i instalaciju fontova na Linuxu.
U katalogu Fontsource možeš da isprobaš svoj tekst u različitim veličinama
i težinama, proveriš koja slova srpske latinice i ćirilice nedostaju
i izabereš više porodica za instalaciju.

## Pokretanje iz izvornog koda

Potrebni su CMake 3.21+, C++20, Qt 6.4+ sa modulima Quick, Quick Controls,
QML, Network, Concurrent i SVG, kao i Fontconfig.

Na Arch Linuxu instaliraj zavisnosti komandom
`sudo pacman -S --needed base-devel cmake qt6-base qt6-declarative qt6-svg fontconfig hicolor-icon-theme`.

Iz korena projekta pokreni

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/wavefonts
```

Za lokalni Arch paket koristi `cd packaging && makepkg -si`.
PKGBUILD-git prati GitHub granu. PKGBUILD.github je predložak za izdanje
i zahteva objavljen tag v0.3.2 i ažuriranje kontrolne sume pomoću updpkgsums.

## Fontovi i oporavak

Za katalog i nove preglede potrebna je internet veza. Pregledi koriste
Fontsource preko jsDelivr. Instalacija je dostupna za Google fontove
iz repozitorijuma google/fonts i važi samo za trenutnog korisnika.

Fontovi se čuvaju u `$XDG_DATA_HOME/fonts/WaveFonts` (podrazumevano
`~/.local/share/fonts/WaveFonts`). Evidencija je u
`$XDG_DATA_HOME/wavefonts/installed.json`. Ako vraćanje rezervne kopije
nije moguće, skriveni direktorijum `.ime.old` ostaje sačuvan. Zatvori
program i proveri sadržaj obe lokacije pre ručnog premeštanja.

## Licenca

Kod aplikacije je pod [MIT licencom](LICENSE). Svaki font ima svoju licencu.
