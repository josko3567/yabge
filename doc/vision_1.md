# YABGE (Yet Another Brawler Game Engine)

Mislio sam napraviti ECS sistem ali posto je Brawler Game Engine, a ne 2D Game Engine
ECS mi je pre generičan za to.

Trebamo svest brawler na naj osnovnije komponente:
- 2 strane koje se bore:
    - Kod svake strane može biti jedan ili više igrača.
- mapa, koja može biti
    - 2D
    - 2.5D (tipa mozes ici po z axisu malo ali je u srcu svega 2D).
- UI za main menu, informacije o healthu i slično.

C biblioteka YABGE bi služila kao nekakvi kostur amo reč, 
dok bi Lua služila za kreiranje novih karaktera, mapa, interakcija itd...

Kao amo rec kao u web programiranje terminima:
- C bi bio HTML + CSS, di se uspostavi kostur same web stranice
- Lua bi bila Javascript koja bi napravila logiku same web stranice

U C-u bi isprogramirali UI, koliko boraca imamo, kakav tip mape koristimo
a u Lui bi kreirali nove mape i svu logiku na njima, nove karaktere, itd...

Problem bi bio ako želimo imati specijalne interkacije između karaktera 
trebalo bi to preko Lue.

Možemo napraviti popis osnovnih spritova i ostali stvari koji bi svi karakteri
trebali imat te bi onda interkacije između njih bile standardne.

Kao grappler karakteri bi kod svakih karaktera koje uvate zatražili da promjene
stanje u grappled stanje i tako slično.

Svi bi karakteri imali standardni način za interakciju između karaktera u kojem
bi dopustili da ovisno o tome koga je server odlučio da je napravio prvi neki input
da upravlja sa tim karakterom na način da mu skina postotak healtha, baci ga unatrag,
stuna ga i sl.

Znači kod svih karatera, ovisno o šta dopustimo unutar samog game engina, bi imali
jedan dio zapisan u C-u koji odlučuje ovisno o nekim posebnim karakteristikama
karaktera 

-----------------------------------------

Zapisujemo igru u C-u i Lua:

Brawler igrice imaju 3 važne tj. najosnovnije komponenta po kojima
čemo raditi arhitekturu samog game engina:

1. To da imamo 2 strane koje se bore, svaka strana ima 1..n karaktera
2. Imamo mapu, koja može biti bilo kakva 2D ili 2.5D (sa malo micanje z-axisa)
3. UI: main menu, health bar, itd...

Također imamo druge stvari kao zvuk, implementacija servera, user input etc...
Ali ovo su amo reč, 3 najvažnije komponente.

U C-u tj. game enginu radi kostur same igre:

- Inicijaliziranje prozora.
- Prikaz grafike.
- Pokretanje audiozapisa.
- User input i kako ga mi parsiramo.
- Implementacija servera.
- Game state, tj. stanje igre se brine unutar C-a
- Game modes.
- UI se postavlja putem C-a, možemo ga modificirat putem Lua skripti 
  ovisno o tome koliko to dopuštamo unutar game engina:
  npr. mogu se mjenjati slike karaktera unutar igre ili se dodati
  novi karakter u izborniku za karaktere ali se nemože mjenjat izgled
  health bar-a i sl.
- Tip mape koji bi mi dopustili, tj. koje sve mogućnosti za kreiranje
  mapa putem Lua skripti mi omogućujemo? Koje funkcije možemo eksportat
  da bi mogli isprogramirat mapu u Lua skripti, koje varijable ćemo
  eksportat i dopustit da Lua skripta modificira. Ovdje je rečeno više
  općenito jer to još nisam isprogramirao ali bi tako nekako trebalo raditi.
- Sve o karakterima (slično mapi)


Za tip mape malo općenito:

Amo reč, želimo samo dopustiti da se kreira najuobičnija mapa.
Imamo jedan foreground sliku za tlo, background sliku za pozadinu

Ovo bi mogli bez Lua ali pošto moramo uzeli bi obe slike za
foreground i background i spremili unutar Lua koda  kao bitmapa.

Te bitmape bi poslali C kodu i svaki sljedeći frame kada nas pita jeli
se dogodio neka nova promjena ovim dvaju exportiranim varijablma
mi bi rekli ne i oni bi koristili stare bitmape.

Sada možda želimo dodat ako je neki igrač napravio 10 napada bez prekida
da se promjeni pozadina.

Npr. inače bi imali neki statični .gif ljudi koji gledaju a kada se
dogodi 10 napada bez prekida zelimo promjeniti pozadinu di se ljudi 
pocnu derati, skakti, vikati i nesto slicno.

Mozemo exportirati tu varijablu sa broj uzastopnih napada i napraviti
logiku unutar Lua skripte da se promjeni pozadina kada se to dogodi taj event.

Programiranje mape unutar Lua skripte ovisi o tome koje mi varijable
exportiramo da se mogu pročitat unutar Lua skripte, i također ovisi
koje mi varijable importamo iz lua skripte koje mjenjaju vrijednosti
unutar samog C koda.

Sa time mislim kad kažem da se kostur same igre isprogramira unutar C-a
a nadopuni se sa Lua kodom.    

ECS bi bio kul ali možemo zato napravit nekakvi hibridni ECS.

-------

YA_FLAGS(lowercase, UPPERCASE, 
  Flag1,
  Flag2,
  Flag3...
)

ya_lowercase_flag_t x = YA_UPPERCASE_FLAG_FlagX

YA_FLAG_TO_STRING(x)

YA_STRUCT(lowecase, UPPERCASE
  kind x, to_string(x)
  kind y, to_string(y)
)

ya_lowercase_struct_t x = ()

YA_STRUCT_TO_STRING(x)
YA_COMMON_TO_STRING(x)