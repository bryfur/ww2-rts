# What the economies read out of accounts.tsv

Each row that an economy uses carries one of these names in a column `key`; the researcher's own name stays in `what`. `date` is 1936-01-01 or 1939-09-01 for levels, a year or a month for what was made.
A row nobody finds is left out, not guessed: the script then takes Germany's by size and marks it borrowed.

1. **Must have**
   - Made in a year, 1935 to 1941: `made.coal`, `made.ore` (iron content), `made.steel` (raw), `made.oil` (crude and synthetic), kt; `made.tanks`, `made.aircraft`, `made.aircraft.combat`, `made.guns` (field, heavy, anti-tank, anti-aircraft, together or apart), pieces; `made.shells`, kt or rounds; `made.trucks`; `launched.warships`, t
   - Brought in, in a year, with the seller in the note: `import.coal`, `import.ore`, `import.steel`, `import.oil`, `import.rubber`, `import.copper`, `import.grain`, kt; `import.aircraft`, pieces
   - At both starts: `stock.oil` (or `.petrol`, `.diesel`, `.fueloil`, `.avgas`), `stock.coal`, `stock.steel`, `stock.shells`, `stock.grain`, kt; `held.tanks`, `held.aircraft.combat`, `held.guns.field`, `held.guns.antitank`
   - Men at both starts, thousands: `service.army`, `service.air`, `service.navy`, `reserve.trained`, `class` (one year's class), `population`
   - Currency: `gold` (with foreign exchange), `exports`, `imports` in a year, `debt.abroad`, `loan` (who, how much, in the note), in the country's own money with `rate` against the dollar for that year; `budget.forces` in a year
2. **Good to have:** thousands at work: `work.farm`, `work.mines`, `work.metal`, `work.build`, `work.transport`, `work.all`, `women.work`, `unemployed`; `railway.wagons`, `railway.locomotives`; `harvest.grain`, `need.grain`, `ration`; `capacity.steel`, `capacity.refinery`, `capacity.shipyards` where above what was made
3. **By region,** per cent of the country, with a town: `region.<name>.coal`, `.steel`, `.ore`, `.metal`; three to six regions that are lost together when an army comes. France: the north, Lorraine, Paris, the centre and south. Britain: one or two. Soviet Union: Moscow, Leningrad, Donets and Dnieper, the Volga, the Urals and beyond, the Caucasus. Italy: north-west, north-east, centre, south. Spain: Asturias and the Basque country, Catalonia, Madrid, the rest.

Spain has two sides from July 1936 to March 1939: a column `side` (Republic, rebels) where the sources allow it.

## What nation missed in France's file (22 December, 11:40); look for the same in the others
Men at both starts by service, population, people at work by branch with women; exports and imports in own money by year and the share of the empire; rubber and grain brought in, steel sold; stores of oil, coal, steel and grain at both starts; lorries for everybody, field and heavy guns, shells of 1936 to 1938; harvest, wagons, locomotives; shares of the regions.
For France these go into `FR/accounts_more.tsv` (columns `date key what value unit source confidence note`) and `FR/sources_more.tsv`.
