# ORION 3.0 – Vrnitev na Zemljo

C++17 / raylib 5.5 / CMake. Deset planetov, pet postaj na vsakem, dve gnezdi, 300 sekund na stopnjo. WASD premikanje, SPACE streljanje proti miskinemu kazalcu, E interakcija, ESC premor, ENTER nadaljevanje ali nova igra. Zapiranje z gumbom okna.

## Windows (MinGW-w64)
Namesti CMake, Git in MinGW-w64 (npr. MSYS2 UCRT64: `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja git`). V terminalu UCRT64 odpri razsirjeno mapo projekta:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
cd build
./orion.exe
```

Za obicajni MinGW terminal lahko namesto Ninja uporabis `-G "MinGW Makefiles"`. CMake pridobi raylib 5.5 prek Git, ce ni namescen. Prva gradnja potrebuje internet. Zazeni iz mape z izvrsno datoteko in podmapo assets.

## Linux/macOS
Namesti C++ prevajalnik, Git, CMake in sistemske odvisnosti raylib (na Ubuntu npr. libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libxcursor-dev libxinerama-dev). Nato `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, `cmake --build build`, `cd build`, `./orion`.

## WebAssembly

V končnem projektu je že pripravljena spletna igra, zgrajena z Emscripten 4.0.10 in raylib 5.5.
Za ponovno gradnjo namesti in aktiviraj Emscripten SDK. Uporabi loceno mapo gradnje:

```
emcmake cmake -S . -B build-web -DPLATFORM=Web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
python -m http.server 8000 --directory build-web
```

Odpri http://localhost:8000/index.html. Brskalnik lahko zahteva uporabnisko
interakcijo za zvok. CMake vkljuci assets v spletni paket in izvozi HEAPF32.
Za vključitev nove gradnje v spletno stran skopiraj index.html, orion.js,
orion.wasm in orion.data iz build-web v nadrejeno mapo igra/.

Preverjena alternativna gradnja v Linuxu: v korenski mapi projekta uporabi
`bash prevedi_web.sh /pot/do/raylib-5.5` (ob aktivnem Emscripten SDK).
Ta pripravi datoteke neposredno v mapi igra/.

## Mehanika
Mapa 3600 x 2640, kamera sledi Orionu. Dan 30 s, noc 30 s; vidni krog 125 px. Mini zemljevid razkrije le mejo, igralca in ladjo. Postaje se nakljucno razporedijo v varnem jedru mape; ladja je del pristajalne postaje. Povrsinski vzorci ostanejo dekorativni. Dodanih je do 110 trdnih ovir na planet, s polmeri 20–65 px in 3–8 stranicami. Kolizijski krog je nekoliko vecji od narisanega mnogokotnika. Prosti koridorji od ladje do postaj in gnezd zagotavljajo dostopnost. Posasti poskusajo lokalni obvoz, brez globalnega iskanja poti. Posasti: rdeci zasledovalec, oranzni cikcak tekač, vijolicni napadalec v sunkih. Stiri zadetke potrebuje vsaka posast. Skupni premor med prejetimi napadi je 1 s, skoda 10; regeneracija 5 vsakih 5 s. Hrana obnovi do 35 zdravja, strelivo doda 45 nabojev. Na novem planetu se zdravje in strelivo ponastavita kot prej. Premor ustavi simulacijo in casovnike. Zvoki so originalni sintetizirani mono PCM WAV, brez zunanjih licenc.

## Preverjanje po gradnji
- Preveri trke igralca, posasti in izstrelkov z ovirami.
- Preveri streljanje proti miski med premikanjem v nasprotno smer.
- Preveri dostop do vseh postaj na vsakem planetu.
- Preveri premik ob gorski meji in sledenje kamere.
- Pocakaj 30 s: zunaj kroga mora biti svet crn; HUD in mini zemljevid ostaneta vidna.
- Preveri 4 zadetke iste posasti, 10 skode na napad in 5 regeneracije na 5 s.
- ESC: cas, posasti, izstrelki in regeneracija morajo mirovati.
- Zberi vse 4 zaloge, vrni se na ladjo; ponovi do zmage. Preveri tudi poraz zaradi casa ali zdravja.

Opomba: izvirna koda main.cpp je nespremenjena. Spletna gradnja je bila uspešno izvedena; za obseg dejanskih brskalniških preizkusov glej PREBERI.txt v korenu projekta.
