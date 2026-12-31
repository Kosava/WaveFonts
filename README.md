# WaveFonts 0.4.0

WaveFonts je Qt 6 aplikacija za pregled i instalaciju fontova na Linuxu.
U katalogu Fontsource možeš da isprobaš svoj tekst u različitim veličinama
i težinama, proveriš koja slova srpske latinice i ćirilice nedostaju
i izabereš više porodica za instalaciju.

[Instalacija](#instalacija-na-arch-linuxu) · [Korišćenje](#korišćenje) · [Plan razvoja](TODO.md)

![Poređenje četiri porodice](docs/compare.png)

## Instalacija na Arch Linuxu

Ako već imaš paket za x86_64, u direktorijumu sa paketom pokreni

```sh
sudo pacman -U ./wavefonts-0.4.0-1-x86_64.pkg.tar.zst
```

Pokreni **WaveFonts** iz menija aplikacija ili komandom `wavefonts`.

## Korišćenje

1. U prikazu **Discover** pretraži porodice po imenu. Suzi izbor po kategoriji ili pismu, ili uključi **Samo variable** za promenljive fontove.
2. Otvori karticu fonta. Upiši svoj tekst ili izaberi **Lat** odnosno **Ћир** za primer. Klizačem promeni veličinu i uporedi dostupne težine.
3. Proveri redove **Srpska latinica** i **Srpska ćirilica**. Filter kataloga koristi podatke o pismu, a u detaljima aplikacija proverava pojedinačna slova u preuzetim fajlovima. Kvadratić označava znak koji nedostaje.
4. Klikni **Instaliraj** za jednu porodicu. Za više porodica vrati se tasterom `Esc`, označi prvu pomoću `Ctrl + klik`, zatim klikni ostale i izaberi **Instaliraj označene**.
5. U prikazu **Installed** možeš da otvoriš folder ili ukloniš porodice instalirane preko WaveFonts-a.

### Omiljeni i poređenje

- Klik na **☆** pamti porodicu. Uključi **Omiljeni** u katalogu ili na stranici **Sistemski** da suziš prikaz. Izbor se čuva i kada zatvoriš program.
- Stranica **Sistemski** prikazuje porodice koje Qt vidi na računaru. Pretraga i pregled rade bez interneta. Uklanjanje fontova ostaje ograničeno na stranicu **Installed**.
- Klik na **⇄** dodaje porodicu u **Poređenje**. Možeš da kombinuješ najviše četiri porodice iz oba izvora. Tekst, veličina i težina menjaju se za sve kartice zajedno. Ako kataloški font nema traženu težinu, na kartici piše najbliža dostupna vrednost.
- Klik na **×** uklanja jednu karticu. **Očisti** prazni izbor za poređenje i ne menja omiljene fontove.

## Pokretanje iz izvornog koda

```sh
git clone --branch develop https://github.com/Kosava/WaveFonts.git
cd WaveFonts
```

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
i zahteva objavljen tag v0.4.0 i ažuriranje kontrolne sume pomoću updpkgsums.

## Fontovi i oporavak

Za katalog i nove preglede potrebna je internet veza. Pregledi koriste
Fontsource preko jsDelivr. Instalacija je dostupna za Google fontove
iz repozitorijuma google/fonts i važi samo za trenutnog korisnika.

Fontovi se čuvaju u `$XDG_DATA_HOME/fonts/WaveFonts` (podrazumevano
`~/.local/share/fonts/WaveFonts`). Evidencija je u
`$XDG_DATA_HOME/wavefonts/installed.json`. Ako vraćanje rezervne kopije
nije moguće, skriveni direktorijum `.ime.old` ostaje sačuvan. Zatvori
program i proveri sadržaj obe lokacije pre ručnog premeštanja.

Kopija kataloga je podrazumevano u `~/.cache/wavefonts/catalog.json`.
Ako osvežavanje ne uspe, aplikacija može da prikaže prethodno sačuvan katalog.
Tema, tekst za probu i veličina ostaju sačuvani između pokretanja.

## Prijava problema

U [GitHub prijavi](https://github.com/Kosava/WaveFonts/issues) navedi verziju
WaveFonts-a, distribuciju, korake za ponavljanje i poruku greške. Ako se problem
javlja samo kod jednog fonta, dodaj ime porodice i izabranu težinu.

## Licenca

Kod aplikacije je pod [MIT licencom](LICENSE). Svaki font ima svoju licencu.
