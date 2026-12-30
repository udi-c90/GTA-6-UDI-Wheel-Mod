GTA 6 UDI WHEEL MOD - v0.9.1
UDI Gaming & Simulation
Ghid de instalare si utilizare | RO

Salutare!

Am dezvoltat acest mod pentru cei care vor sa conduca in GTA 6 cu volan, pedale si schimbator, cat mai aproape de senzatia unui simulator auto.

Am folosit un Thrustmaster TX pentru dezvoltare, calibrare si teste.
Am testat si o versiune anterioara cu un Logitech G29 pe alt calculator, unde volanul a functionat. Am testat modul pe Vodka si pe Vodka Continued prin Americas Launcher, cu ViceHook 0.35.0, pe buildul 1.0.2.1 (1794606036). Am inclus propriile reglaje de Force Feedback, pe care le poti modifica dupa preferinte si in functie de volanul tau. Este inca o versiune in dezvoltare; nu am verificat toate modelele de volane si toate launcherele.

Am facut modul pentru utilizare offline/single-player. Ai nevoie de Windows, un volan compatibil DirectInput, pedale, un launcher compatibil cu ViceHook si o versiune compatibila a jocului. Schimbatorul si aplicatia de head tracking sunt optionale. Nu am inclus jocul, launcherul sau ViceHook in arhiva.

============================================================
1. DESCARCA VICEHOOK
============================================================

ViceHook este necesar pentru ca jocul sa incarce modul meu. Nu este suficient sa copiezi doar modul daca ViceHook nu este deja instalat.

Pagina oficiala ViceHook:
https://github.com/0x000NULL/vicehook/releases

Recomand versiunea 0.35.0, cea cu care am testat eu:
https://github.com/0x000NULL/vicehook/releases/tag/v0.35.0

1. Deschide pagina versiunii 0.35.0.
2. Deruleaza pana la sectiunea Assets (la baza paginii; extinde lista daca este necesar).
3. Descarca fisierul ViceHook-0.35.0-windows-x64.zip.
   Nu descarca arhiva Source code, deoarece aceasta contine codul sursa, nu fisierele de instalare.
4. Click dreapta pe arhiva descarcata > Extract All / Extragere totala.
5. In folderul extras vei gasi un folder numit bin.

Daca ai deja ViceHook 0.35.0 functional in launcherul pe care il folosesti, nu trebuie sa il reinstalezi. Poti trece direct la pasul 3. Daca schimbi versiunea ViceHook, fa o copie de siguranta a fisierelor vechi in afara folderului mods.

============================================================
2. INSTALEAZA VICEHOOK MANUAL
============================================================

Inainte de instalare, inchide complet jocul si launcherul.

A. Gaseste folderul mods al launcherului tau.

   - Vodka (standalone):
     Deschide folderul in care ai instalat VODKA, apoi folderul mods.
     Exemplu: D:\Games\VODKA\mods
     Litera discului si locatia pot fi diferite la tine.

   - Americas Launcher cu Vodka Continued:
     Apasa Win + R, scrie %LOCALAPPDATA%\vodka-continued\mods
     si apasa Enter.
     Aceasta este locatia pe care am folosit-o eu pentru test.

   - Americas Launcher cu versiunea Vodka clasica:
     Verifica folderul mods al runnerului activ. In functie de instalare,
     acesta poate fi:
     %LOCALAPPDATA%\vodka\mods
     sau
     %LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods
     Nu am testat aceasta varianta separat. Nu copia in toate folderele
     la intamplare; foloseste folderul din care runnerul tau incarca modurile.

   - Alte launchere:
     Verifica daca accepta ViceHook si in ce folder incarca modurile.
     Ghidul proiectului ViceHook pentru launchere:
     https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/launchers.md
     Nu pot garanta compatibilitatea cu alte launchere netestate.

B. Deschide folderul bin din arhiva ViceHook extrasa.

   Pentru instalarea manuala standard, copiaza fisierele:
     ViceHook.dll
     ViceLua.asi
     ViceLuau.asi
     ViceJS.asi
     ViceModSdk.asi
     ViceMenu.asi (optional, daca vrei meniul ViceMenu)

C. Lipeste fisierele direct in folderul mods identificat la punctul A.
   NU copia folderul bin cu totul. Fisierele .dll si .asi trebuie sa fie
   direct in mods, nu in mods\bin.

   Daca ai deja un trainer sau alt meniu functional, ViceMenu.asi nu este
   obligatoriu pentru modul meu. Nu instala doua copii ale ViceHook si
   nu suprascrie alte moduri fara o copie de siguranta.

   Pachetul oficial ViceHook include si install.bat, ca alternativa la
   instalarea manuala. Eu recomand pasii manuali de mai sus daca vrei
   sa alegi exact folderul launcherului. Nu este necesar sa rulezi
   install.bat daca ai copiat corect fisierele din bin.

============================================================
3. INSTALEAZA GTA 6 UDI WHEEL MOD
============================================================

1. Extrage arhiva GTA_6_UDI_Wheel_Mod_v0.9.1.zip.
2. Deschide folderul mods din arhiva mea.
3. Vei gasi fisierul UDI_WheelMod.asi si folderul UDI_WheelMod.
4. Selecteaza AMBELE (fisierul si folderul), apasa Ctrl + C si lipeste-le
   cu Ctrl + V in ACELASI folder mods in care ai instalat ViceHook.
5. Pastreaza continutul folderului UDI_WheelMod nemodificat la prima
   instalare. Nu scoate executabilele sau fisierele INI din acel folder.

La final, structura trebuie sa arate asa:

mods\
    ViceHook.dll
    ViceLua.asi
    ViceLuau.asi
    ViceJS.asi
    ViceModSdk.asi
    ViceMenu.asi          (optional)
    UDI_WheelMod.asi
    UDI_WheelMod\
        UDI_WheelReader.exe
        UDI_CameraMouse23.exe
        WheelHardware.ini
        WheelTuning.ini

ATENTIE: UDI_WheelMod.asi trebuie sa se afle langa ViceHook.dll, iar
folderul UDI_WheelMod trebuie sa se afle tot acolo. Nu crea mods\mods.

Daca ai o versiune UDI mai veche, fa mai intai backup in afara
folderului mods. Nu lasa doua pluginuri UDI active (de exemplu
UDI_ManualTransmission.asi si UDI_WheelMod.asi).

============================================================
4. CONFIGUREAZA VOLANUL DIRECT DIN JOC
============================================================

1. Conecteaza volanul, pedalele si schimbatorul (daca ai). Verifica in
   programul producatorului ca sunt detectate si ca FFB este activ.
2. Porneste jocul normal, din launcherul tau. Nu trebuie sa deschizi
   manual UDI_WheelReader.exe, UDI_CameraMouse23.exe sau un fisier BAT.
3. Intra in joc si apasa Ctrl + U. Apare meniul GTA 6 UDI Wheel Mod.
4. La prima instalare se deschide Hardware setup automat. Daca vrei
   sa refaci configurarea ulterior, alege Hardware setup (wheel / pedals).
   Fa configurarea doar cand vehiculul este oprit.
5. Urmeaza pasii afisati pe ecran:
   - Centreaza volanul, elibereaza pedalele si pune schimbatorul pe N.
     Apasa Enter.
   - Vireaza complet stanga si apoi dreapta, conform instructiunilor.
   - La fiecare pedala, elibereaz-o si apas-o complet cand ti se cere.
   - Tine fiecare treapta solicitata si apasa Enter pentru mapare.
   - Pentru ambreiaj, schimbator sau trepte pe care nu le ai, apasa S
     cand apare optiunea de a sari peste acel pas.
   - Apasa Enter la final pentru a salva. Esc anuleaza configurarea.
6. Asteapta conectarea readerului (porneste automat), apoi selecteaza
   START wheel control din meniu. Verifica directia si pedalele pe loc.
7. Selecteaza vehiculul si modul de transmisie dorit, apoi testeaza
   la viteza mica.

Navigare: sageti sus/jos pentru selectare, stanga/dreapta pentru valori,
Enter pentru confirmare si Esc/Backspace pentru intoarcere.
Meniul se deschide implicit cu Ctrl + U. Poti modifica shortcut-urile
in Keyboard shortcuts. Pentru oprire, alege STOP wheel control;
Ctrl + Alt + K este oprirea de urgenta. Ctrl + Shift + U este shortcutul
de recuperare a meniului.

============================================================
5. REAL AUTOMATIC - MODUL MANUAL CU PADELE (M)
============================================================

Alege Real Automatic in Transmission & clutch. Am presetat pozitiile
schimbatorului H pentru a le folosi ca selector al cutiei automate:

   H1 = P (Parking)
   H2 = D (Drive)
   H3 = S (Sport)
   H4 = M (Manual, schimbare din padele)
   R  = Reverse (marsarier)
   Schimbator liber, fara treapta selectata = N (Neutral)

Acestea sunt setarile implicite incluse in pachetul de distributie.
Poti modifica pozitiile din Transmission & clutch, la optiunile
Real auto P, D, R, N, S si M slot. Alege un slot liber ca sa nu existe
conflicte. La actualizare pastrez pozitiile deja salvate de fiecare
utilizator, daca nu le modifica. Nu mai folosesc butoanele separate
Sport toggle si Manual mode toggle: selecteaza S sau M cu schimbatorul.

Intra in Controls / button mapping. Selecteaza Paddle shift up (+),
apasa Enter si actioneaza padela de urcare. Selecteaza Paddle shift
down (-), apasa Enter si actioneaza padela de coborare. Poti folosi si
taste de pe tastatura. Selecteaza H4 (sau slotul M configurat) pentru
a schimba manual din padele.

La intrarea in M din mers, cutia pastreaza treapta curenta de mers inainte.
Pe HUD apare M1, M2, M3 etc. Fiecare apasare a padelei schimba o treapta.
Cutia refuza retrogradarea care ar supratura motorul, nu poate depasi
numarul de trepte disponibile si revine in M1 la oprirea masinii.
In M nu se face schimbarea automata in treapta superioara; D si S isi
pastreaza comportamentul initial.

In meniu afisez acum numele raportat de DirectInput pentru volanul
calibrat, nu eticheta fixa TX. Daca numele nu poate fi citit, afisez
un mesaj generic de conectare.

============================================================
v0.9.1 - GEOMETRIE DRIFT SI AMBREIAJ PROGRESIV
============================================================

In Force feedback & assists / Tyre & steering geometry:
- Adaptive drift geometry: activ implicit. Folosesc bracajul nativ
  verificat cand este disponibil. Setup-urile cu bracaj mare verificat
  nu sunt reduse prin procentul standard al handling-ului.
- Unreported drift lock: 60 grade (reglabil). Daca jocul nu raporteaza
  bracajul si detectez derapaj cu unghi mare sustinut, folosesc aceasta
  estimare pentru vehicul pana cand geometria nativa devine disponibila
  sau schimbi vehiculul. Nu este o masuratoare directa.
- Drift anti-lock force: 100%. Reduc progresiv forta excesiva spre
  capatul cursei volanului in derapaj; pastrez directia normala si
  contravirarea utila. La un volan puternic incepe cu intensitate mica.

In Transmission & clutch:
- Clutch bite point: 55%, engagement range: 70%, engagement curve: 100%.
- Clutch torque assist: 100%. Folosesc aceasta asistenta doar ca
  aproximare de rezerva cand cuplarea nativa nu poate fi confirmata.
  Nu adauga acceleratie.
- Am imbunatatit controlul ambreiajului nativ, inclusiv patinarea
  progresiva. In N sau cu ambreiajul complet apasat poti tura motorul
  si in mers, fara sa fii nevoit sa tii frana, cand modul verifica
  efectiv cuplul zero in transmisie. Pe configuratiile neconfirmate,
  modul aplica protectia de rezerva, iar turarea poate fi limitata.
- Am testat decuplarea si turarea in manual in Vodka Continued.
  La cuplare partiala pot aparea rar momente cu turatie joasa si
  accelerare lenta; mai am de imbunatatit patinarea ambreiajului.
- HUD Real Automatic afiseaza treapta efectiva in D si S (D1, D2,
  S1, S2 etc.).

============================================================
6. FORCE FEEDBACK
============================================================

Am lasat FFB activ implicit si am inclus reglajele pe care le folosesc
eu cu Thrustmaster TX. La un alt volan, intensitatea poate fi diferita.
Inainte de primul START, verifica in meniul Force feedback & assists
Master intensity si Motor limit. Pentru un volan puternic, incepe cu
valori reduse, apoi creste treptat pana obtii comportamentul dorit.

Am inclus reglaje pentru forta de centrare, amortizare la viteze
diferite, frecare, inertie, aderenta si efecte ale drumului. Nu trebuie
sa modifici fisierele INI; poti schimba reglajele direct din joc.

Daca apare in meniu avertismentul "Driver reports conflicting FFB
switch status", opreste vehiculul. Verifica in panoul producatorului
si pe volan ca FFB este intr-adevar activ. Cu wheel control si FFB ON,
intra in Force feedback & assists, selecteaza Confirm driver FFB ON
si apasa Enter. Apasa Enter inca o data DOAR dupa ce ai verificat
ca FFB este activ. Dupa salvare, selecteaza START wheel control.

Confirmarea ramane salvata doar pentru volanul respectiv. Clear driver
confirmation o sterge. Nu confirma daca exista un comutator FFB oprit,
o problema de alimentare/siguranta sau gain zero. Daca volanul dezvolta
forte neasteptate, opreste imediat modul cu Ctrl + Alt + K.

============================================================
7. CE AM INCLUS IN MOD
============================================================

- Manual: schimbator H si ambreiaj. Real Automatic: P, R, N, D, S, M,
  cu mapare configurabila. Simple Automatic: cutia jocului.
  D schimba mai devreme la mers relaxat, S mai turat; acceleratia la
  maximum intarzie schimbarea treptelor. Modurile se pot schimba din mers.
- Pornirea motorului la apasarea acceleratiei (implicit ON, configurabil).
  Dupa oprire, elibereaza si apasa din nou acceleratia cand masina
  este aproape stationara. In manual, foloseste N sau ambreiajul.
- Profile separate Car / Moto / Boat, de la 180 la 1800 de grade.
  Configureaza si rotatia reala a volanului in programul producatorului.
  Nu garantez sincronizarea 1:1 a animatiei volanului din joc.
  Motocicletele folosesc transmisia compatibila fara marsarier fortat;
  barcile folosesc propulsia nativa.
- Force Feedback configurabil, inclusiv pentru motociclete si barci,
  cu efecte adaptate tipului de vehicul si datelor disponibile din joc.
- Mapare butoane de pe volan, schimbator si tastatura: semnalizare,
  avarii, lumini, claxon, frana de mana, privire si functiile modului.
- Driving HUD discret: modul cutiei, treapta, viteza si RPM; poti
  modifica pozitia, dimensiunea si elementele afisate.
- Head tracking: implicit OFF. Foloseste OpenTrack cu iesirea FreeTrack
  (AITrack optional) si activeaza Head tracking in meniul principal.
  Functioneaza si separat de camera cockpit ajustabila.
- Camera cockpit ajustabila (EXPERIMENTALA): inaltime, distanta, FOV,
  hide character. Daca imaginea se distorsioneaza, dezactiveaz-o si
  foloseste camera originala first person (F7 pe launcherul testat).
- Realistic Handling si Native Stability, configurabile pentru masini
  compatibile.
- Salvarea automata a reglajelor, calibrarii si maparilor. Le poti
  modifica din joc si le pastrezi la urmatoarea pornire.

============================================================
8. ACTUALIZARE, DEZINSTALARE SI DEPANARE
============================================================

La actualizare: inchide jocul si readerul, fa backup la UDI_WheelMod.asi
si la folderul UDI_WheelMod, apoi inlocuieste doar UDI_WheelMod.asi,
UDI_WheelReader.exe si UDI_CameraMouse23.exe daca actualizarea este
compatibila. Nu suprascrie fisierele INI daca vrei sa pastrezi setarile,
calibrarea si maparile existente.

Daca meniul nu apare: verifica daca ViceHook.dll si UDI_WheelMod.asi
sunt in acelasi mods al launcherului activ. Verifica ViceHook.log si
incearca Ctrl + Shift + U. Verifica sa nu ai doua copii ale modului.

Daca volanul nu este detectat: verifica dispozitivul in driverul
producatorului, apoi refa Hardware setup din joc. Nu porni manual readerul.

Daca alte functii nu merg, verifica versiunea jocului, ViceHook,
maparile si setarile volanului. Logurile de diagnostic din UDI_WheelMod
pot fi utile pentru a analiza problema. Nu distribui public INI-urile
personale sau logurile fara sa le verifici.

La dezinstalare: inchide jocul, muta UDI_WheelMod.asi si intregul folder
UDI_WheelMod in afara folderului mods. Nu sterge ViceHook daca alte
moduri il folosesc si nu modifica fisierele originale ale jocului.

Multumesc pentru testare si pentru feedback!
UDI Gaming & Simulation

v0.9.1: testele automate de regresie, inclusiv geometria adaptiva,
forta la drift, controlul progresiv al ambreiajului, cuplul zero
si HUD D/S, au trecut. Am facut si un test de aproximativ 21 minute
cu transmisia manuala pe Vodka Continued: motorul s-a turat liber
in N si cu ambreiajul complet apasat, fara propulsie semnificativa
nedorita in testele respective. Nu am validat inca separat revizia
noua de neutru in Real Automatic. Compatibilitatea cu alte tipuri de
transmisii, vehicule, volane si launchere ramane in curs de testare.
Vezi NOTICE_UDI.txt si folderul THIRD_PARTY pentru copyright si licente.
