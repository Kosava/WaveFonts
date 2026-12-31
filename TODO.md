# Plan razvoja za WaveFonts

## Pre objave izdanja 0.4.0

- [ ] Proveriti preuzimanje kataloga, prikaz i instalaciju Google fonta preko mreže. Potvrditi da ga druga aplikacija vidi i da nestaje posle uklanjanja.
- [ ] Prekinuti vezu tokom grupne instalacije. Proveriti poruku o grešci, ponovni pokušaj i stanje već instaliranih porodica.
- [ ] Proveriti Arch paket u čistom sistemu, uključujući pokretanje iz menija i uklanjanje paketa.
- [ ] Napraviti tag `v0.4.0`, proveriti arhivu izvornog koda i zameniti `SKIP` stvarnom SHA-256 sumom u `packaging/PKGBUILD.github`.
- [ ] Uz GitHub izdanje priložiti provereni paket za x86_64, kontrolnu sumu i beleške o izmenama.

## Pouzdanost i testovi

- [ ] Dodati testove za prazan ili oštećen katalog i rad bez mreže sa prethodno sačuvanim katalogom.
- [ ] Testirati proveru pisma na fontu kojem nedostaje samo jedno slovo, kao i kada preuzimanje dela fonta ne uspe.
- [ ] Automatizovati CMake build i CTest za minimalnu i noviju podržanu verziju Qt-a.
- [ ] Proveriti prikaz pri skaliranju ekrana od 125% i 200% u obe teme.

## Predlozi za naredne verzije

- [ ] Organizovanje omiljenih fontova u kolekcije.
- [ ] Izvoz i ponovno otvaranje izbora za poređenje.
- [ ] Prevod interfejsa na engleski.
- [ ] Izvoz probnog teksta u PNG ili PDF.

Uputstva za pokretanje i lokalno testiranje su u [README.md](README.md).
