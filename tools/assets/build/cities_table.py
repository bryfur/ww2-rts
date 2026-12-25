# The landmarks of the great cities for data/map/landmarks.tsv: landmarks_table.py writes them behind its own. New cities go to the end, never between.
# Each: name, model, lon, lat, the way its front looks (compass degrees; a number with 'm' is measured on the map itself, counter-clockwise from its east to the model's x axis), clear, length, depth, height, source.
# W Q...: the position is Wikidata's (CC0), sometimes moved by some metres so that the building stands between the streets round it as the map has them (plan.py draws both). Sizes: at the head of paris.py and its like.
import math
from plan import north, project
def at(c, x, y):
    """x, y metres on the turned map from the point c = (lon, lat): lon, lat."""
    (cx, cy), (a, b) = project(*c), c
    for _ in range(12): p, q, r = project(a, b), project(a + 1e-4, b), project(a, b + 1e-4); m = [(q[0] - p[0]) * 1e4, (r[0] - p[0]) * 1e4, (q[1] - p[1]) * 1e4, (r[1] - p[1]) * 1e4]; d = m[0] * m[3] - m[1] * m[2]; u, v = cx + x - p[0], cy + y - p[1]; a += (m[3] * u - m[1] * v) / d; b += (m[0] * v - m[2] * u) / d
    return a, b
W = 'place: Wikidata '
MAP = '; set between the streets of the map'
PARIS = [
 ('Eiffel Tower', 'Eiffel_1', 2.294479, 48.858296, 314.5, 85, 130, 130, 312, 'Q243'),
 ('Notre-Dame, Paris', 'NotreDame_1', 2.350019, 48.852924, 297, 0, 51, 130, 96, 'Q2981'),
 ('Arc de Triomphe', 'ArcDeTriomphe_1', 2.295040, 48.873780, 116, 95, 48, 28, 50, 'Q64436'),
 ('Sacré-Coeur, Montmartre', 'SacreCoeur_1', 2.342950, 48.886700, 188, 0, 45, 97, 91, 'Q28785'),
 ('Louvre, Cour Carrée', 'LouvreCourt_1', 2.338400, 48.860350, '58.5m', 0, 184, 176, 43, 'Q1075988'),
 ('Louvre, along the Seine', 'LouvreSouth_1', 2.333548, 48.860540, '-32.5m', 0, 488, 80, 41, 'Q1075988'),
 ('Louvre, rue de Rivoli', 'LouvreNorth_1', 2.334956, 48.862375, '139.9m', 0, 488, 80, 41, 'Q1075988'),
 ('Arc de Triomphe du Carrousel', 'ArcCarrousel_1', 2.332900, 48.861690, 116, 30, 26, 11, 19, 'Q631104'),
 ('Les Invalides', 'Invalides_1', 2.312430, 48.855437, '164.5m', 0, 197, 278, 107, 'Q188977'),
 ('Panthéon, Paris', 'PantheonParis_1', 2.346056, 48.846212, '237.7m', 0, 87, 116, 83, 'Q188856'),
 ('Opéra Garnier', 'OperaGarnier_1', 2.331851, 48.871992, '0m', 0, 101, 160, 62, 'Q187840'),
 ('La Madeleine', 'Madeleine_1', 2.324461, 48.870021, '-39.1m', 0, 45, 125, 34, 'Q330564'),
 ('Grand Palais', 'GrandPalais_1', 2.312564, 48.866158, '71.5m', 0, 242, 158, 60, 'Q457318'),
 ('Petit Palais', 'PetitPalais_1', 2.314641, 48.866129, '251.5m', 0, 126, 91, 37, 'Q820892'),
 ('Gare du Nord', 'GareDuNord_1', 2.355295, 48.881428, 200, 0, 184, 241, 39, 'Q745942'),
 ("Gare de l'Est", 'GareDeLEst_1', 2.359289, 48.877070, '-33m', 0, 182, 185, 34, 'Q757180'),
 ('Gare de Lyon', 'GareDeLyon_1', 2.374405, 48.844259, '212.3m', 0, 110, 200, 68, 'Q747541'),
 ('Gare Saint-Lazare', 'GareSaintLazare_1', 2.325125, 48.876800, '-4m', 0, 192, 204, 30, 'Q747506'),
 ("Gare d'Orsay", 'GareDOrsay_1', 2.326527, 48.859972, 25, 0, 190, 78, 36, 'Q23402'),
 ('Gare Montparnasse', 'GareMontparnasse_1', 2.320551, 48.841169, '127.6m', 0, 98, 141, 24, 'Q631114; the old station, on the place de Rennes'),
 ('Hôtel de Ville, Paris', 'HotelDeVille_1', 2.352222, 48.856389, 297, 0, 147, 86, 51, 'Q640968'),
 ('Saint-Sulpice', 'SaintSulpice_1', 2.334929, 48.850995, 270, 0, 58, 114, 72, 'Q295844'),
 ('Vendôme column', 'Vendome_1', 2.329431, 48.867500, '45m', 60, 8, 8, 44, 'Q643520'),
 ('Column of July, Bastille', 'Bastille_1', 2.369167, 48.853056, 270, 60, 18, 18, 52, 'Q269641'),
 ('Obelisk, place de la Concorde', 'Obelisk_1', 2.321133, 48.865475, 116, 100, 8, 8, 32, 'Q1503331'),
 ('Saint-Jacques tower', 'SaintJacques_1', 2.348778, 48.857764, 297, 28, 13, 13, 57, 'Q1431547'),
 ('Porte Saint-Denis', 'PorteSaintDenis_1', 2.352642, 48.869802, 205, 18, 27, 8, 25, 'Q684594'),
 ('Porte Saint-Martin', 'PorteSaintMartin_1', 2.355530, 48.869190, 205, 14, 20, 7, 18, 'Q950217'),
 ('Palais de Chaillot', 'Chaillot_1', 2.288070, 48.862340, 134.5, 0, 392, 123, 27, 'Q13360213; built 1935 to 1937; a plain mass, because its architects are not dead for seventy years', '1937-05-25', ''),
 ('Palais Bourbon', 'PalaisBourbon_1', 2.318523, 48.861930, '139.1m', 0, 112, 110, 26, 'Q936633'),
 ('Palais du Luxembourg', 'Luxembourg_1', 2.337353, 48.848711, '-10.4m', 0, 100, 100, 30, 'Q329852'),
 ('Institut de France', 'Institut_1', 2.337034, 48.857170, '151.3m', 0, 118, 62, 45, 'Q377066'),
 ('Sainte-Chapelle', 'SainteChapelle_1', 2.345114, 48.855122, 297, 0, 20, 45, 75, 'Q193193'),
 ('Conciergerie', 'Conciergerie_1', 2.345606, 48.856289, '-37m', 0, 103, 25, 47, 'Q138101'),
 ('Palais de Justice, Paris', 'PalaisDeJustice_1', 2.344882, 48.855537, 117, 0, 126, 132, 31, 'Q143080'),
 ('École militaire', 'EcoleMilitaire_1', 2.303900, 48.852200, 314.5, 0, 212, 97, 33, 'Q273480'),
 ('Val-de-Grâce', 'ValDeGrace_1', 2.341944, 48.840556, 285, 0, 36, 65, 44, 'Q2601262'),
 ('Saint-Augustin', 'SaintAugustin_1', 2.319148, 48.875742, '7m', 0, 46, 96, 80, 'Q550157'),
 ('Sainte-Trinité', 'Trinite_1', 2.331396, 48.877334, '-2m', 0, 36, 92, 66, 'Q586142'),
 ('Saint-Eustache', 'SaintEustache_1', 2.345200, 48.863400, 290, 0, 49, 114, 61, 'Q1338207'),
 ('Saint-Germain-des-Prés', 'SaintGermain_1', 2.334444, 48.853889, 280, 0, 33, 72, 52, 'Q334186'),
 ('Bourse, Paris', 'Bourse_1', 2.341197, 48.869181, '239.8m', 0, 43, 77, 24, 'Q1854102'),
 ('Palais-Royal', 'PalaisRoyal_1', 2.337472, 48.864371, 200, 0, 104, 322, 20, 'Q329948'),
 ('Les Halles', 'Halles_1', 2.345200, 48.862100, 200, 0, 260, 102, 25, 'Q913434'),
 ('Moulin Rouge', 'MoulinRouge_1', 2.332222, 48.884167, 190, 0, 30, 21, 22, 'Q151030'),
 ("Gare d'Austerlitz", 'GareDAusterlitz_1', 2.366348, 48.841714, '-15m', 0, 86, 292, 28, 'Q734017'),
 ('Pont des Arts', 'PontArts_1', 2.337908, 48.858538, '58.5m', 0, 160, 12, 14, 'Q1329141'),
]
# Open places: name, what (lawn, grove: trees but for `clear` metres on both sides of its middle line, gravel, square), lon, lat, turn on the map, clear (of the others: metres of trees along the long sides), length, depth. Seen on the map's plan.
PARIS_GROUNDS = [
 ('Cours la Reine', 'grove', 2.310678, 48.864253, -11.3, 8, 1050, 72),
 ("Quai d'Orsay", 'grove', 2.312825, 48.863119, -10.8, 10, 760, 70),
 ('Champ de Mars', 'lawn', 2.298287, 48.855868, -57.9, 45, 960, 230),
 ('Gardens of the Trocadéro', 'lawn', 2.289889, 48.861222, -57.9, 60, 230, 280),
 ('Esplanade des Invalides', 'lawn', 2.313192, 48.860844, 74, 50, 430, 230),
 ('Gardens of the Invalides', 'lawn', 2.312826, 48.856079, 74, 14, 440, 270),
 ('Tuileries, flower beds', 'lawn', 2.329700, 48.862726, -39, 16, 215, 325),
 ('Tuileries, groves', 'grove', 2.325331, 48.864080, -39, 18, 488, 325),
 ('Place du Carrousel', 'lawn', 2.332270, 48.862087, -36, 0, 300, 200),
 ('Cour Napoléon', 'square', 2.335067, 48.861331, -36, 0, 300, 125),
 ('Place de la Concorde', 'square', 2.321133, 48.865475, -39, 0, 212, 340),
 ('Place Vendôme', 'square', 2.329444, 48.867500, 45, 0, 140, 124),
 ('Parvis Notre-Dame', 'square', 2.348556, 48.853394, -40, 0, 100, 95),
 ('Garden of Notre-Dame', 'lawn', 2.350501, 48.852662, -40, 15, 230, 120),
 ("Place de l'Hôtel de Ville", 'square', 2.350875, 48.856380, 50, 0, 130, 75),
 ('Place Saint-Sulpice', 'square', 2.333418, 48.850829, -14, 0, 85, 60),
]
LONDON = [
 ('Palace of Westminster', 'Westminster_1', -0.124674, 51.499445, '-290.6m', 0, 268, 110, 119, 'Q62408; its two towers where Q41225 and Q1858077 have them'),
 ('Tower of London', 'TowerOfLondon_1', -0.076042, 51.508243, '-29m', 0, 190, 178, 38, 'Q1528473'),
 ("St Paul's Cathedral", 'StPauls_1', -0.098306, 51.513778, 262, 0, 92, 160, 111, 'Q173882'),
 ('Westminster Abbey', 'WestminsterAbbey_1', -0.127367, 51.499400, 268, 0, 80, 158, 70, 'Q5933'),
 ('Buckingham Palace', 'BuckinghamPalace_1', -0.142000, 51.501000, 57, 0, 112, 136, 38, 'Q42182'),
 ("Nelson's Column", 'NelsonsColumn_1', -0.127944, 51.507750, 172, 50, 20, 23, 52, 'Q842089'),
 ('National Gallery', 'NationalGallery_1', -0.128459, 51.508869, 172, 0, 142, 62, 30, 'Q180788'),
 ('St Martin-in-the-Fields', 'StMartin_1', -0.126644, 51.508942, 262, 0, 26, 62, 59, 'Q1335201'),
 ('St Pancras station', 'StPancras_1', -0.125507, 51.530310, '7m', 0, 124, 272, 82, 'Q720102'),
 ("King's Cross station", 'KingsCross_1', -0.123293, 51.531072, '-21m', 0, 84, 256, 38, 'Q219867'),
 ('British Museum', 'BritishMuseum_1', -0.126944, 51.519444, 152, 0, 114, 110, 40, 'Q6373'),
 ('Royal Albert Hall', 'AlbertHall_1', -0.177480, 51.501050, 180, 0, 75, 92, 41, 'Q193639'),
 ('Westminster Cathedral', 'WestminsterCathedral_1', -0.139475, 51.495825, 300, 0, 52, 104, 87, 'Q739364'),
 ('Natural History Museum', 'NaturalHistory_1', -0.176111, 51.496111, 171, 0, 212, 66, 59, 'Q309388'),
 ('The Monument', 'Monument_1', -0.085944, 51.510139, 180, 12, 10, 10, 62, 'Q607700'),
 ('Battersea power station', 'Battersea_1', -0.144444, 51.481100, 262, 0, 162, 66, 103, 'Q810953; its western half, which stood alone until 1941'),
 ('Senate House', 'SenateHouse_1', -0.128793, 51.521063, '17.7m', 0, 46, 116, 64, 'Q3478501'),
 ('County Hall', 'CountyHall_1', -0.118889, 51.501944, 280, 0, 232, 94, 44, 'Q2916209'),
 ('Euston Arch', 'EustonArch_1', -0.133275, 51.527689, '14m', 0, 68, 18, 23, 'Q5414359; pulled down in 1961'),
 ('Bank of England', 'BankOfEngland_1', -0.088493, 51.514169, 165, 0, 122, 92, 37, 'Q183231'),
 ('Royal Exchange', 'RoyalExchange_1', -0.087222, 51.513611, 262, 0, 56, 102, 48, 'Q1241240'),
 ('Marble Arch', 'MarbleArch_1', -0.158889, 51.513056, 150, 40, 20, 12, 14, 'Q845529'),
 ('Paddington station', 'Paddington_1', -0.177222, 51.516667, 140, 0, 112, 228, 21, 'Q214788'),
 ('Victoria station', 'Victoria_1', -0.144307, 51.495071, '141.5m', 0, 152, 218, 27, 'Q985210'),
 ('Waterloo station', 'Waterloo_1', -0.113711, 51.503020, '126.9m', 0, 232, 230, 29, 'Q795691'),
 ('Liverpool Street station', 'LiverpoolStreet_1', -0.081300, 51.518600, 200, 0, 122, 198, 47, 'Q801124'),
 ('Charing Cross station', 'CharingCross_1', -0.124077, 51.507825, '212.7m', 0, 74, 168, 30, 'Q801128'),
 ("St Thomas' Hospital", 'StThomas_1', -0.119589, 51.499549, '249.6m', 0, 274, 74, 28, 'Q1143779; read off the bank of the map'),
 ('Somerset House', 'SomersetHouse_1', -0.117305, 51.510991, '8m', 0, 152, 124, 35, 'Q1344889; read off the streets of the map'),
 ('Victoria Memorial', 'VictoriaMemorial_1', -0.139713, 51.501927, 57, 0, 32, 32, 26, 'Q1333411; read off the streets of the map'),
 ('Westminster Bridge', 'WestminsterBridge_1', -0.121862, 51.500952, '-12m', 0, 254, 27, 14, 'Q456960; not on the map, so it stands there like a building'),
 ('Blackfriars Bridge', 'BlackfriarsBridge_1', -0.104381, 51.509895, '74m', 0, 232, 33, 14, 'Q880843; as the one before'),
]
BERLIN = [
 ('Brandenburg Gate', 'BrandenburgGate_1', 13.377722, 52.516272, 84, 0, 66, 24, 26, 'Q82425'),
 ('Reichstag', 'Reichstag_1', 13.376111, 52.518611, 264, 0, 142, 116, 75, 'Q151897; burnt out in February 1933'),
 ('Berlin Cathedral', 'BerlinCathedral_1', 13.401193, 52.519094, 245, 0, 134, 84, 114, 'Q154563'),
 ('Berlin Palace', 'BerlinPalace_1', 13.401914, 52.517287, 155, 0, 198, 122, 71, 'Q170119'),
 ('Victory Column, Königsplatz', 'VictoryColumn_1', 13.372200, 52.518700, 84, 60, 21, 21, 61, 'none: before the west front of the Reichstag, 250 m from it; taken down in 1938', '', '1938-07-01'),
 ('Victory Column, Großer Stern', 'VictoryColumn1939_1', 13.350111, 52.514510, 84, 70, 21, 21, 67, 'Q154987', '1939-06-02', ''),
 ('Funkturm', 'Funkturm_1', 13.278181, 52.505056, 180, 30, 26, 26, 150, 'Q699724'),
 ('Anhalter Bahnhof', 'AnhalterBahnhof_1', 13.381944, 52.503056, 30, 0, 94, 200, 35, 'Q695244'),
 ('Red Town Hall', 'RedTownHall_1', 13.408484, 52.518503, 320, 0, 102, 91, 94, 'Q155210'),
 ('French church on the Gendarmenmarkt', 'GendarmenmarktChurch_1', 13.392222, 52.514444, 175, 0, 40, 60, 71, 'Q315694'),
 ('German church on the Gendarmenmarkt', 'GendarmenmarktChurch_1', 13.392506, 52.512756, 355, 0, 40, 60, 71, 'Q315644'),
 ('Schauspielhaus', 'Schauspielhaus_1', 13.391700, 52.513600, 85, 0, 78, 64, 32, 'Q702548'),
 ('Altes Museum', 'AltesMuseum_1', 13.398889, 52.519444, 155, 0, 89, 60, 25, 'Q156722'),
 ('Zeughaus', 'Zeughaus_1', 13.396872, 52.518097, '-2m', 0, 93, 93, 22, 'Q196970'),
 ('Kaiser Wilhelm Memorial Church', 'MemorialChurch_1', 13.335253, 52.504810, 265, 25, 51, 64, 113, 'Q153951'),
 ('Charlottenburg Palace', 'Charlottenburg_1', 13.295833, 52.521000, 170, 0, 442, 82, 49, 'Q154996'),
 ('Olympic Stadium', 'OlympicStadium_1', 13.239444, 52.514722, 174, 0, 316, 230, 35, 'Q151374', '1936-04-01', ''),
 ('Tempelhof airport, new building', 'Tempelhof_1', 13.390991, 52.481089, '210.5m', 0, 900, 400, 23, 'Q9686; the shell of 1937 to 1941', '1937-06-01', ''),
 ('Air ministry', 'AirMinistry_1', 13.383486, 52.508674, '98.5m', 0, 181, 121, 24, 'Q466157', '1936-02-01', ''),
 ('New chancellery', 'Chancellery_1', 13.380062, 52.511265, '-1m', 0, 402, 29, 20, 'Q14524204', '1939-01-07', ''),
 ('Karstadt, Hermannplatz', 'Karstadt_1', 13.424299, 52.487366, 260, 0, 92, 62, 71, 'Q62063223'),
 ("St Mary's, Berlin", 'StMary_1', 13.406681, 52.520458, 280, 14, 30, 79, 90, 'Q679101'),
 ('St Nicholas, Berlin', 'StNicholas_1', 13.407510, 52.516816, 280, 14, 28, 71, 84, 'Q679052'),
 ('Stettiner Bahnhof', 'StettinerBahnhof_1', 13.385500, 52.532601, '31.5m', 0, 92, 148, 26, 'Q673721'),
 ('Lehrter Bahnhof', 'LehrterBahnhof_1', 13.368736, 52.524430, '5.8m', 0, 62, 198, 28, 'Q1097; the old one, a little to the south of today\'s'),
 ('Potsdamer Bahnhof', 'PotsdamerBahnhof_1', 13.375530, 52.507030, 5, 0, 58, 188, 26, 'Q9299678'),
 ('Görlitzer Bahnhof', 'GoerlitzerBahnhof_1', 13.433134, 52.497514, '238m', 0, 68, 168, 36, 'Q514151'),
 ('Schlesischer Bahnhof', 'SchlesischerBahnhof_1', 13.434817, 52.510457, '233m', 0, 112, 218, 23, 'Q683239'),
]
# Bridges with a model for all of it (bridges.py): name, model, the crossing on the map, length from quay to quay there, arches, remark
PARIS_BRIDGES = [
 ('Pont Neuf, north arm', 'PontNeufNorth_1', 2.341886, 48.857772, 133, 7, 'Q335277'),
 ('Pont Neuf, south arm', 'PontNeufSouth_1', 2.340833, 48.856552, 70, 5, 'Q335277'),
 ('Pont Alexandre III', 'PontAlexandre_1', 2.313546, 48.863663, 150, 1, 'Q390418'),
 ('Pont de la Concorde', 'PontConcorde_1', 2.319589, 48.863372, 152, 5, ''),
 ('Pont Royal', 'PontRoyal_1', 2.329920, 48.860127, 112, 5, ''),
 ('Pont des Invalides', 'PontInvalides_1', 2.310389, 48.863749, 147, 4, ''),
 ("Pont de l'Alma", 'PontAlma_1', 2.301846, 48.863488, 142, 3, ''),
 ('Pont de Passy', 'PontPassy_1', 2.287125, 48.856038, 128, 3, '; since 1948 Bir-Hakeim'),
 ('Pont Mirabeau', 'PontMirabeau_1', 2.275400, 48.846733, 158, 3, ''),
 ('Pont au Change', 'PontChange_1', 2.346882, 48.856702, 104, 3, ''),
 ('Pont Notre-Dame', 'PontNotreDame_1', 2.348612, 48.856122, 108, 3, ''),
 ("Pont d'Arcole", 'PontArcole_1', 2.350557, 48.855469, 98, 1, ''),
 ('Pont Saint-Michel', 'PontSaintMichel_1', 2.344624, 48.854042, 56, 3, ''),
 ('Petit-Pont', 'PetitPont_1', 2.346951, 48.853303, 40, 1, ''),
 ('Pont au Double', 'PontAuDouble_1', 2.348470, 48.852631, 40, 1, ''),
 ("Pont de l'Archevêché", 'PontArcheveche_1', 2.351584, 48.851578, 68, 3, ''),
 ('Pont Louis-Philippe', 'PontLouisPhilippe_1', 2.354376, 48.853793, 98, 3, ''),
 ('Pont Marie', 'PontMarie_1', 2.357322, 48.852754, 92, 5, ''),
 ('Pont de la Tournelle', 'PontTournelle_1', 2.355501, 48.850674, 120, 3, ''),
 ('Pont de Sully, south arm', 'PontSully_1', 2.357929, 48.849766, 158, 3, ''),
 ('Pont de Sully, north arm', 'PontSullySouth_1', 2.360580, 48.850565, 88, 1, ''),
 ("Pont d'Austerlitz", 'PontAusterlitz_1', 2.366125, 48.845018, 206, 5, ''),
 ('Pont de Bercy', 'PontBercy_1', 2.375092, 48.838039, 168, 5, ''),
]
BERLIN_BRIDGES = [
 ('Oberbaumbrücke', 'OberbaumBridge_1', 13.445586, 52.501773, 150, 7, ''),
]
LONDON_BRIDGES = [
 ('Tower Bridge', 'TowerBridge_1', -0.075369, 51.505508, 244, 3, ''),
 ('London Bridge', 'LondonBridge_1', -0.087647, 51.507875, 205, 5, '; the one of 1831'),
 ('Southwark Bridge', 'SouthwarkBridge_1', -0.094064, 51.508872, 226, 5, ''),
 ('Lambeth Bridge', 'LambethBridge_1', -0.122816, 51.494533, 227, 5, ''),
]
LONDON_GROUNDS = [
 ('Trafalgar Square', 'square', -0.128061, 51.508014, -9, 0, 115, 95),
 ("Queen's Gardens", 'lawn', -0.139297, 51.501645, -72, 0, 120, 70),
 ('Garden of Buckingham Palace, lawn', 'lawn', -0.144096, 51.500103, 17, 0, 150, 130),
 ('Garden of Buckingham Palace', 'grove', -0.144959, 51.501090, -18, 0, 320, 110),
 ("St James's Park, west", 'grove', -0.136328, 51.501979, 5, 0, 390, 225),
 ("St James's Park, east", 'grove', -0.131899, 51.503076, 9, 0, 240, 340),
 ('Horse Guards Parade', 'gravel', -0.128164, 51.504430, 8, 0, 110, 150),
 ('Forecourt of Buckingham Palace', 'gravel', -0.140681, 51.501528, -72, 0, 140, 78),
 ('Constitution Hill, trees by the palace', 'grove', -0.142163, 51.501938, -20, 0, 170, 38),
 ('Buckingham Gate, trees by the palace', 'grove', -0.140146, 51.500673, -55, 0, 80, 62),
 ('Moat of the Tower', 'lawn', -0.076100, 51.508297, -29, 0, 232, 216),
 ('Parliament Square', 'lawn', -0.126903, 51.500670, -8, 0, 85, 75),
 ("St Paul's Churchyard", 'square', -0.098223, 51.513758, -8, 0, 190, 110),
]
BERLIN_GROUNDS = [
 ('Lustgarten', 'square', 13.399970, 52.518478, 20, 0, 95, 110),
 ('Gendarmenmarkt', 'square', 13.392341, 52.513601, 90, 0, 250, 110),
 ('Königsplatz', 'lawn', 13.373574, 52.518729, 0, 35, 270, 250),
 ('Tiergarten, south of the Charlottenburger Chaussee', 'grove', 13.363485, 52.513009, 0, 0, 1700, 460),
 ('Tiergarten, north of it', 'grove', 13.360936, 52.516167, -1, 0, 1180, 175),
 ('Tiergarten, by the Königsplatz', 'grove', 13.372687, 52.516768, -1, 0, 440, 150),
 ('Tiergarten, north-east of the Großer Stern', 'grove', 13.353178, 52.515590, 0, 0, 180, 90),
 ('Tiergarten, west of the Großer Stern', 'grove', 13.345446, 52.511911, 0, 0, 620, 440),
 ('Tiergarten, between Reichstag and gate', 'grove', 13.375509, 52.516899, -2, 0, 190, 150),
 ('Pariser Platz', 'square', 13.378621, 52.516346, 2, 0, 118, 118),
 ('Platz vor dem Brandenburger Tor', 'square', 13.377257, 52.516193, 2, 0, 60, 95),
]
KREML = (37.6178, 55.7517); OFF = (-8, 16)                                # the Kremlin's places in metres of the map from this point; all of it moved a little, so that its walls stand clear of the streets along the river
TOWERS = [('Vodovzvodnaya Tower', 'KremlinVodovzvodnaya', -154, -453, 62, 'Q3402977'), ('Annunciation Tower', 'KremlinTower', -75, -362, 35, 'Q4087733'), ('Taynitskaya Tower', 'KremlinTowerB', 68, -251, 41, 'Q4449979'), ('First Nameless Tower', 'KremlinTower', 132, -221, 35, 'Q7218098'), ('Second Nameless Tower', 'KremlinTower', 213, -187, 35, 'Q4127800'), ('Petrovskaya Tower', 'KremlinTower', 311, -152, 35, 'Q4361168'),
 ('Beklemishevskaya Tower', 'KremlinRound', 384, -129, 47, 'Q4081399'), ('Konstantino-Yeleninskaya Tower', 'KremlinTower', 291, 13, 35, 'Q4231334'), ('Nabatnaya Tower', 'KremlinTowerB', 245, 78, 41, 'Q3408867'), ('Tsarskaya Tower', 'KremlinTsar', 218, 122, 21, 'Q2035463'), ('Spasskaya Tower', 'KremlinSpasskaya', 196, 142, 71, 'Q2416732'), ('Senatskaya Tower', 'KremlinTower', 59, 222, 35, 'Q4416095'), ('Nikolskaya Tower', 'KremlinNikolskaya', -77, 296, 71, 'by the plan'),
 ('Corner Arsenalnaya Tower', 'KremlinArsenalTower', -176, 350, 60, 'Q4468959'), ('Middle Arsenalnaya Tower', 'KremlinTowerB', -189, 173, 41, 'Q3403048'), ('Troitskaya Tower', 'KremlinTroitskaya', -209, 9, 80, 'Q2373544'), ('Komendantskaya Tower', 'KremlinTowerB', -225, -130, 41, 'Q3402966, there without a place of its own'), ('Oruzheynaya Tower', 'KremlinTower', -238, -265, 35, 'Q4337192, there without a place of its own'), ('Borovitskaya Tower', 'KremlinBorovitskaya', -241, -382, 54, 'Q1984617')]
def kremlin():
    """The wall in pieces of 24 and 30 m, each on its own ground, for the hill falls 25 m to the river; between them the towers."""
    out = []; n = len(TOWERS); p = [(x + OFF[0], y + OFF[1]) for _, _, x, y, *_ in TOWERS]; deg = lambda a, b: math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
    for i, (name, model, _, _, high, src) in enumerate(TOWERS):
        a, b, c = p[i - 1], p[i], p[(i + 1) % n]; u, v = math.radians(deg(a, b)), math.radians(deg(b, c)); t = math.degrees(math.atan2(math.sin(u) + math.sin(v), math.cos(u) + math.cos(v))); w = {'KremlinArsenalTower': 25, 'KremlinTsar': 9}.get(model, 18); out.append((name, model + '_1', *at(KREML, *b), f'{t:.1f}m', 0, w, w, high, src))
    for i in range(n):
        a, b = p[i], p[(i + 1) % n]; L = math.dist(a, b); best = min(((abs(j * 24 + k * 30 - (L - 7)), j, k) for j in range(6) for k in range(16) if j + k)); m = ['A'] * best[1] + ['B'] * best[2]; s = (L - best[1] * 24 - best[2] * 30) / 2
        for k in m: h = 24 if k == 'A' else 30; f = (s + h / 2) / L; s += h; out.append((f'Kremlin wall {len(out) - n + 1}', f'KremlinWall{k}_1', *at(KREML, a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f), f'{deg(a, b):.1f}m', 0, h, 6, 12, 'between the towers'))
    return out
IN = lambda x, y: at(KREML, x + OFF[0], y + OFF[1])
MOSCOW = kremlin() + [
 ('Kutafya Tower and Trinity bridge', 'KremlinKutafya_1', *IN(-277, 14), '-83m', 0, 18, 118, 15, 'Q1981947'),
 ('Ivan the Great Bell Tower', 'IvanTheGreat_1', *IN(40, -90), 270, 0, 46, 22, 82, 'Q957441'),
 ('Dormition Cathedral, Moscow', 'DormitionCathedral_1', *IN(-24, -88), 270, 0, 27, 40, 46, 'Q748910'),
 ('Cathedral of the Archangel', 'ArchangelCathedral_1', *IN(42, -154), 270, 0, 23, 36, 40, 'Q917830'),
 ('Annunciation Cathedral', 'AnnunciationCathedral_1', *IN(6, -164), 270, 0, 18, 23, 29, 'Q1160154'),
 ('Grand Kremlin Palace', 'GrandKremlinPalace_1', *IN(-72, -214), '32m', 0, 126, 66, 45, 'Q1370087'),
 ('Kremlin Armoury', 'KremlinArmoury_1', *IN(-182, -285), '55m', 0, 122, 26, 26, 'Q1304121'),
 ('Kremlin Senate', 'KremlinSenate_1', *IN(5, 174), '329.5m', 0, 102, 92, 40, 'Q930376'),
 ('Kremlin Arsenal', 'KremlinArsenal_1', *IN(-114, 159), '75m', 0, 192, 72, 22, 'Q704562'),
 ('Kremlin, military school', 'KremlinSchool_1', *IN(115, 86), '329.5m', 0, 112, 68, 24, 'by the plan; 1934'),
 ("Lenin's Mausoleum", 'Mausoleum_1', *IN(77, 250), '149.5m', 0, 152, 25, 12, 'Q191414'),
 ("Saint Basil's Cathedral", 'StBasil_1', *IN(297, 170), 270, 0, 54, 56, 64, 'Q129846'),
 ('State Historical Museum', 'HistoricalMuseum_1', *IN(-88, 366), '59.5m', 0, 66, 114, 63, 'Q1140429'),
 ('GUM', 'GUM_1', *IN(146, 386), '329.5m', 0, 246, 92, 40, 'Q549498'),
 ('Hotel Moskva', 'HotelMoskva_1', 37.6165, 55.756611, '59.5m', 0, 126, 102, 52, 'Q1350689; opened in 1935'),
 ('Gosplan building', 'Gosplan_1', 37.615846, 55.757959, '-38m', 0, 122, 36, 44, 'Q19909528; 1935'),
 ('Bolshoi Theatre', 'Bolshoi_1', 37.618611, 55.760278, 163, 0, 78, 106, 41, 'Q138908'),
 ('Manege', 'Manege_1', 37.612222, 55.753333, '86m', 0, 170, 49, 19, 'Q1889165'),
 ('Pashkov House', 'PashkovHouse_1', 37.607969, 55.749562, '345m', 0, 94, 32, 36, 'Q949402'),
 ('House on the Embankment', 'HouseOnTheEmbankment_1', 37.611912, 55.743446, '38m', 0, 142, 182, 41, 'Q1504212'),
 ('Shukhov Tower', 'ShukhovTower_1', 37.611389, 55.717222, 180, 25, 41, 41, 160, 'Q662367'),
 ('Kazan station', 'KazanStation_1', 37.656419, 55.773860, '306.9m', 0, 202, 194, 67, 'Q1432585'),
 ('Leningrad station', 'LeningradStation_1', 37.655382, 55.776584, '36.6m', 0, 68, 132, 34, 'Q1344454'),
 ('Yaroslavl station', 'YaroslavlStation_1', 37.657737, 55.777400, '33.5m', 0, 126, 138, 38, 'Q1329088'),
 ('Kiev station', 'KievStation_1', 37.564939, 55.742672, '128m', 0, 152, 242, 51, 'Q666886'),
 ('Novodevichy Convent', 'Novodevichy_1', 37.556583, 55.725972, 355, 0, 180, 264, 70, 'Q270725'),
]
MOSCOW_BRIDGES = [
 ('Krymsky Bridge', 'KrymskyBridge_1', 37.599221, 55.733921, 253, 1, 'Q2361244; the one of 1938'),
 ('Bolshoy Kamenny Bridge', 'GreatStoneBridge_1', 37.612230, 55.746777, 83, 1, 'Q916741; the one of 1938'),
 ('Bolshoy Moskvoretsky Bridge', 'MoskvoretskyBridge_1', 37.624397, 55.749038, 51, 1, 'Q4092754; the one of 1938'),
]
MOSCOW_GROUNDS = [
 ('Red Square', 'square', *IN(118, 296), 149.5, 0, 330, 84), ("Saint Basil's descent", 'square', *IN(330, 90), 122, 0, 200, 70), ('Manezhnaya Square', 'square', *IN(-290, 330), 62, 0, 230, 110),
 ('Kremlin, Cathedral Square', 'square', *IN(8, -118), 14, 0, 90, 80), ('Kremlin, Ivanovskaya Square', 'square', *IN(110, -20), 150, 0, 170, 110), ('Kremlin, Senate Square', 'square', *IN(-62, 60), 60, 0, 130, 60), ('Kremlin, gardens on the slope', 'lawn', *IN(60, -210), 27, 0, 300, 55), ('Kremlin, Taynitsky Garden', 'grove', *IN(235, -95), 24, 0, 220, 110),
 ('Kremlin, by the palace', 'square', *IN(-130, -130), 60, 0, 190, 110), ('Alexander Garden, north', 'grove', *IN(-232, 200), 88, 0, 260, 44), ('Alexander Garden, south', 'grove', *IN(-272, -150), 86, 0, 260, 40), ('Kremlin, by the river', 'lawn', *IN(-20, -345), 38, 0, 260, 34),
 ('Kremlin, by the Armoury', 'lawn', *IN(-150, -352), 45, 0, 240, 120), ('Kremlin, palace court', 'square', *IN(-165, -190), 60, 0, 170, 120), ('Kremlin, inside the Spasskaya', 'square', *IN(178, 88), 122, 0, 150, 90), ('Kremlin, under the wall, east', 'lawn', *IN(210, -155), 22, 0, 280, 56), ('Kremlin, by the river, east', 'lawn', *IN(200, -222), 24, 0, 330, 44),
 ('Red Square, by the Spasskaya', 'square', *IN(238, 178), 149.5, 0, 130, 96), ('Borovitskaya Square', 'square', *IN(-292, -405), 60, 0, 130, 100), ('Kremlin, by Ivan the Great', 'square', *IN(98, -105), 14, 0, 110, 120), ('Kremlin, before the Arsenal', 'square', *IN(-150, 20), 75, 0, 150, 90), ('Kremlin, south-east', 'lawn', *IN(265, -20), 122, 0, 190, 70), ('Kremlin, by the river, west', 'lawn', *IN(-125, -430), 50, 0, 150, 40), ('Alexander Garden, middle', 'square', *IN(-260, 20), 86, 0, 90, 60),
 ('Kremlin, behind the Senate', 'square', *IN(40, 232), 149.5, 0, 250, 40), ('Red Square, by the stands', 'square', *IN(166, 208), 149.5, 0, 130, 60), ('Kremlin, by the cathedrals', 'square', *IN(-60, -130), 60, 0, 120, 70), ('Kremlin, between Armoury and wall', 'square', *IN(-222, -240), 62, 0, 120, 50),
]
R_ = lambda x, y: at((12.4830, 41.8955), x, y)                            # Wikidata's places, in metres of the map from the Victor Emmanuel monument
ROME = [
 ('Colosseum', 'Colosseum_1', *R_(710, -652), '-25m', 0, 192, 160, 48, 'Q10285'),
 ("St Peter's Basilica", 'StPeters_1', *R_(-2372, 987), 90, 0, 158, 224, 137, 'Q12512'),
 ("St Peter's Square", 'StPetersSquare_1', *R_(-2117, 963), 90, 0, 246, 278, 41, 'Q83425'),
 ('Vatican palace', 'VaticanPalace_1', *R_(-2190, 1106), 90, 0, 122, 112, 35, 'Q2943, by the plan'),
 ('Vatican museums', 'VaticanMuseum_1', *R_(-2290, 1322), 180, 0, 98, 302, 23, 'Q2943, by the plan'),
 ('Victor Emmanuel II Monument', 'Vittoriano_1', *R_(-6, -76), 342, 0, 136, 128, 67, 'Q506234'),
 ('Pantheon, Rome', 'PantheonRome_1', *R_(-470, 393), 355, 0, 58, 78, 44, 'Q99309'),
 ("Castel Sant'Angelo", 'SantAngelo_1', *R_(-1305, 970), 178, 0, 112, 112, 50, 'Q486382'),
 ('Arch of Constantine', 'ArchConstantine_1', *R_(572, -688), 200, 35, 28, 11, 21, 'Q5786'),
 ('Arch of Titus', 'ArchTitus_1', *R_(414, -574), 115, 25, 15, 8, 16, 'Q723887'),
 ('Arch of Septimius Severus', 'ArchSeverus_1', *R_(115, -314), 125, 25, 25, 15, 21, 'Q162353'),
 ("Trajan's Column", 'TrajansColumn_1', *R_(100, 27), 160, 30, 7, 7, 41, 'Q192784'),
 ('Column of Marcus Aurelius', 'AureliusColumn_1', *R_(-194, 613), 80, 30, 7, 7, 45, 'Q265384'),
 ('St John Lateran', 'Lateran_1', *R_(1820, -1249), 110, 0, 74, 142, 48, 'Q84090'),
 ('Santa Maria Maggiore', 'MariaMaggiore_1', *R_(1313, 91), 135, 0, 72, 94, 75, 'Q186282'),
 ('St Paul Outside the Walls', 'StPaulsRome_1', *R_(-856, -4019), 270, 0, 74, 139, 65, 'Q231699'),
 ('Basilica of Maxentius', 'Maxentius_1', *R_(405, -430), 205, 0, 102, 64, 33, 'Q371921'),
 ('Baths of Caracalla', 'Caracalla_1', *R_(653, -1761), 40, 0, 222, 120, 36, 'Q502098'),
 ('Theatre of Marcellus', 'Marcellus_1', *R_(-328, -367), 50, 0, 100, 54, 33, 'Q659138'),
 ('Temple of Hercules Victor', 'HerculesTemple_1', *R_(-256, -728), 0, 25, 18, 18, 14, 'Q576929'),
 ('Temple of Portunus', 'PortunusTemple_1', *R_(-237, -671), 0, 25, 13, 21, 16, 'Q849241'),
 ('Temple of Saturn', 'SaturnTemple_1', *R_(61, -348), 60, 20, 22, 33, 17, 'Q746721'),
 ('Forum Romanum', 'Forum_1', *R_(238, -424), '-41m', 0, 190, 71, 25, 'between the two arches'),
 ('Palatine, vaults over the Circus', 'Palatine_1', *R_(223, -880), 218, 0, 242, 62, 35, 'general knowledge'),
 ('Capitol', 'Capitol_1', *R_(-48, -217), 300, 0, 99, 98, 53, 'Q34925'),
 ('Santa Maria in Aracoeli', 'Aracoeli_1', *R_(20, -166), 292, 0, 45, 106, 28, 'Q318660'),
 ('Trinità dei Monti and the Spanish Steps', 'TrinitaDeiMonti_1', *R_(136, 1135), 245, 0, 44, 58, 40, 'Q1229008'),
 ('Trevi Fountain', 'Trevi_1', *R_(82, 596), 190, 0, 51, 38, 26, 'Q185382'),
 ('Palazzo Farnese', 'PalazzoFarnese_1', *R_(-1018, 12), 40, 0, 60, 66, 32, 'Q848386'),
 ('Palazzo Venezia', 'PalazzoVenezia_1', *R_(-117, 90), 75, 0, 86, 74, 38, 'Q1123879'),
 ('Quirinal Palace', 'Quirinal_1', *R_(419, 459), 290, 0, 123, 113, 27, 'Q223079'),
 ('Palace of Justice, Rome', 'PalaceOfJustice_1', *R_(-952, 1052), 170, 0, 173, 160, 49, 'Q2047650'),
 ("Sant'Agnese in Agone", 'SantAgnese_1', *R_(-838, 446), 80, 0, 43, 48, 67, 'Q1192577'),
 ("Sant'Andrea della Valle", 'SantAndrea_1', *R_(-683, 121), 10, 0, 45, 93, 80, 'Q1631593'),
 ('Church of the Gesù', 'Gesu_1', *R_(-262, 63), 285, 0, 41, 79, 58, 'Q719794'),
 ('San Carlo al Corso', 'SanCarlo_1', 12.4776, 41.9053, 70, 0, 43, 87, 72, 'none: general knowledge'),
 ('Pyramid of Cestius', 'PyramidCestius_1', *R_(-375, -2089), 180, 30, 31, 31, 36, 'Q725404'),
 ('Porta Maggiore', 'PortaMaggiore_1', *R_(2629, -712), 100, 30, 33, 8, 25, 'Q751318'),
 ('Termini station', 'Termini_1', 12.501515, 41.900777, '224m', 0, 132, 217, 20, 'none: the ends of the rails on the map; the old station'),
 ('Ponte Sisto', 'PonteSisto_1', 12.470794, 41.892336, '30m', 0, 116, 16, 10, 'Q586329; not on the map, so it stands there like a building'),
]
ROME_BRIDGES = [
 ("Ponte Sant'Angelo", 'PonteSantAngelo_1', 12.466462, 41.901901, 125, 5, 'Q870476'), ('Ponte Vittorio Emanuele II', 'PonteVittorio_1', 12.464308, 41.901176, 112, 3, 'Q770949'), ('Ponte Umberto I', 'PonteUmberto_1', 12.471373, 41.902686, 105, 3, 'Q2785646'),
 ('Ponte Cavour', 'PonteCavour_1', 12.474193, 41.904991, 107, 5, 'Q2792530'), ('Ponte Garibaldi', 'PonteGaribaldi_1', 12.474511, 41.890859, 127, 2, ''),
]
ROME_GROUNDS = [
 ("Before St Peter's", 'square', *R_(-2168, 968), 84.7, 0, 130, 90), ("St Peter's Square, middle", 'square', *R_(-2065, 951), 84.7, 0, 180, 130), ('Circus Maximus', 'lawn', *R_(92, -1062), -43, 0, 560, 120), ('Forum Romanum, ground', 'gravel', *R_(268, -445), -41, 0, 330, 100), ('Palatine', 'grove', *R_(300, -760), -43, 0, 300, 190),
 ('Forum of Trajan', 'gravel', *R_(140, -40), -35, 0, 120, 70), ('Piazza Venezia', 'square', *R_(-32, 82), 100, 0, 110, 84), ('Piazza Navona', 'square', *R_(-790, 440), 84, 0, 240, 52), ('Colosseum, round about', 'square', *R_(700, -648), -25, 0, 230, 196), ('Baths of Caracalla, garden', 'lawn', *R_(653, -1761), 45, 0, 330, 320),
 ('Spanish Steps, ground', 'square', *R_(84, 1116), 20, 0, 70, 46), ('Capitol, slope', 'grove', *R_(-40, -300), 30, 0, 110, 60), ('Vatican gardens', 'grove', *R_(-2610, 1090), -5, 0, 260, 420), ('Piazza dei Cinquecento', 'square', *R_(1540, 655), 44, 0, 180, 110),
]
VIENNA = [
 ("St Stephen's Cathedral, Vienna", 'Stephansdom_1', 16.373256, 48.208427, 297, 0, 74, 108, 136, 'Q5943'),
 ('Hofburg, new castle', 'NeueBurg_1', 16.365993, 48.204990, '225m', 0, 194, 80, 31, 'Q46242'),
 ('Hofburg', 'Hofburg_1', 16.365643, 48.207498, '307.6m', 0, 182, 120, 54, 'Q46242'),
 ('Parliament, Vienna', 'ParliamentVienna_1', 16.3587, 48.20805, 105, 0, 142, 124, 26, 'Q702121'),
 ('City hall, Vienna', 'CityHallVienna_1', 16.3574, 48.2108, 105, 0, 154, 132, 102, 'Q686468'),
 ('Burgtheater', 'Burgtheater_1', 16.361389, 48.210278, 285, 0, 138, 96, 35, 'Q308720'),
 ('Vienna State Opera', 'OperaVienna_1', 16.369167, 48.203333, 199, 0, 106, 90, 39, 'Q209937'),
 ('Karlskirche', 'Karlskirche_1', 16.3719, 48.1983, 340, 0, 68, 62, 72, 'none: general knowledge'),
 ('Upper Belvedere', 'Belvedere_1', 16.3809, 48.1915, 190, 0, 136, 28, 30, 'Q211818, there the middle of the garden'),
 ('Votive Church', 'Votivkirche_1', 16.3591, 48.21545, 150, 0, 56, 88, 99, 'Q254476'),
 ('Giant wheel, Prater', 'Riesenrad_1', 16.395919, 48.216831, 90, 40, 67, 22, 67, 'Q697578'),
 ('Museum of the History of Art', 'MuseumVienna_1', 16.3616, 48.203881, 318, 0, 171, 80, 65, 'Q95569'),
 ('Museum of Natural History', 'MuseumVienna_1', 16.359931, 48.205131, 138, 0, 171, 80, 65, 'Q688704'),
 ('University of Vienna', 'UniversityVienna_1', 16.359722, 48.213056, 105, 0, 163, 140, 30, 'Q165980'),
 ('Karl-Marx-Hof', 'KarlMarxHof_1', 16.363719, 48.249450, 70, 0, 302, 18, 39, 'Q513211'),
 ('Westbahnhof, Vienna', 'WestbahnhofVienna_1', 16.337778, 48.196667, 85, 0, 76, 148, 36, 'Q698145; the old station of 1858'),
 ('Schönbrunn Palace', 'Schoenbrunn_1', 16.3129, 48.18563, 27, 0, 186, 186, 24, 'Q131330'),
 ('Gloriette', 'Gloriette_1', 16.3087, 48.1782, 27, 30, 99, 20, 25, 'none: general knowledge'),
 ('Peterskirche, Vienna', 'Peterskirche_1', 16.37, 48.209444, 110, 0, 29, 40, 52, 'Q693884; the way it looks is a guess'),
]
VIENNA_BRIDGES = [('Reichsbrücke', 'Reichsbruecke_1', 16.407531, 48.227058, 862, 1, 'Q684821; the one of 1937')]
VIENNA_GROUNDS = [
 ('Heldenplatz', 'square', 16.3640, 48.2064, 37, 0, 190, 150), ('Maria-Theresien-Platz', 'lawn', 16.3608, 48.2045, 45, 0, 170, 90), ('Volksgarten', 'grove', 16.3614, 48.2083, 75, 0, 230, 130), ('Rathauspark', 'grove', 16.3594, 48.2106, 75, 0, 300, 120), ('Burggarten', 'grove', 16.3662, 48.2042, 45, 0, 200, 110), ('Stephansplatz', 'square', 16.3727, 48.2086, 27, 0, 120, 90),
 ('Schönbrunn, parterre', 'lawn', 16.3113, 48.1828, -23, 0, 200, 470), ('Schönbrunn, by the palace', 'lawn', 16.3134, 48.1848, -23, 0, 620, 150),
 ('Heldenplatz, to the Ring', 'lawn', 16.362733, 48.205488, -51, 0, 330, 110),
 ('Schönbrunn, gardens west', 'grove', 16.3076, 48.1836, -23, 0, 330, 330), ('Schönbrunn, gardens east', 'grove', 16.3146, 48.1809, -23, 0, 330, 330), ('Belvedere garden', 'lawn', 16.3802, 48.1942, 80, 0, 480, 110), ('Karlsplatz', 'grove', 16.3713, 48.1997, 15, 0, 170, 110), ('Sigmund-Freud-Platz', 'lawn', 16.3603, 48.2148, 30, 0, 130, 80),
]
PRAGUE = [
 ('St Vitus Cathedral', 'StVitus_1', 14.400556, 50.090833, 258, 0, 64, 126, 97, 'Q5949'),
 ('Prague Castle', 'PragueCastle_1', 14.400859, 50.090783, 168, 0, 382, 118, 41, 'Q193369'),
 ('Church of Our Lady before Týn', 'TynChurch_1', 14.4227, 50.08771, 262, 0, 32, 54, 80, 'Q1453427'),
 ('Old Town Hall, Prague', 'TownHallPrague_1', 14.420607, 50.087108, 82, 0, 64, 60, 69, 'Q2332231; with the wing that burnt in May 1945'),
 ('Powder Tower, Prague', 'PowderTower_1', 14.427778, 50.087222, 280, 0, 13, 13, 65, 'Q1488700'),
 ('Old Town bridge tower', 'BridgeTowerOld_1', 14.414973, 50.085996, '-15m', 0, 12, 12, 48, 'none: the end of the bridge on the map'),
 ('Lesser Town bridge towers', 'BridgeTowerLesser_1', 14.408588, 50.086889, '-105m', 0, 26, 11, 47, 'none: the end of the bridge on the map'),
 ('National Theatre, Prague', 'NationalTheatrePrague_1', 14.413611, 50.081111, 10, 0, 46, 122, 40, 'Q732697'),
 ('National Museum, Prague', 'NationalMuseumPrague_1', 14.430417, 50.079843, '213.5m', 0, 108, 92, 70, 'Q188112'),
 ('St Nicholas, Lesser Town', 'StNicholasLesser_1', 14.403611, 50.087778, 268, 0, 38, 72, 79, 'Q2420392'),
 ('St Nicholas, Old Town', 'StNicholasOld_1', 14.4197, 50.0879, 172, 0, 42, 29, 47, 'none: general knowledge'),
 ('Wilson station, Prague', 'WilsonStation_1', 14.435833, 50.083056, '238.9m', 0, 232, 104, 44, 'Q751174'),
 ('Petřín tower', 'PetrinTower_1', 14.39505, 50.083544, 90, 20, 18, 18, 59, 'Q12256'),
 ('St Peter and St Paul, Vyšehrad', 'Vysehrad_1', 14.417644, 50.064427, 270, 25, 30, 54, 58, 'Q616334'),
 ('Strahov Monastery', 'Strahov_1', 14.389282, 50.085963, 260, 0, 113, 88, 50, 'Q969482'),
 ('Municipal House', 'MunicipalHouse_1', 14.42824, 50.08762, 235, 0, 75, 78, 50, 'Q2334312'),
 ('Rudolfinum', 'Rudolfinum_1', 14.4156, 50.09, 160, 0, 87, 75, 25, 'Q1130137'),
]
PRAGUE_BRIDGES = [('Charles Bridge', 'CharlesBridge_1', 14.411385, 50.086484, 316, 10, 'Q204871')]
PRAGUE_GROUNDS = [
 ('Wenceslas Square', 'square', 14.426655, 50.081877, -52.7, 0, 640, 56),
 ('Old Town Square', 'square', 14.4215, 50.0876, 8, 0, 110, 90), ('Castle, courts', 'square', 14.4000, 50.0905, 12, 0, 330, 110), ('Hradčanské náměstí', 'square', 14.3967, 50.0895, 15, 0, 150, 70), ('Petřín hill', 'grove', 14.3965, 50.0830, 85, 0, 620, 420), ('Letná', 'grove', 14.4150, 50.0955, -5, 0, 900, 180), ('Castle, south gardens', 'grove', 14.4010, 50.0898, 12, 0, 380, 44), ('Stag Moat', 'grove', 14.4000, 50.0924, 18, 0, 560, 80), ('Park before Wilson station', 'grove', 14.4340, 50.0837, 59, 0, 330, 80),
]
BUDAPEST = [
 ('Hungarian Parliament', 'ParliamentBudapest_1', 19.045556, 47.506944, '268m', 0, 268, 100, 96, 'Q11819'),
 ('Buda Castle', 'BudaCastle_1', 19.039722, 47.496111, '116m', 0, 306, 100, 61, 'Q46313'),
 ('Matthias Church', 'MatthiasChurch_1', 19.034167, 47.501944, 240, 0, 34, 60, 78, 'Q493133'),
 ("Fisherman's Bastion", 'FishermansBastion_1', 19.0349, 47.5023, 60, 0, 121, 42, 26, 'Q493117'),
 ("St Stephen's, Budapest", 'StStephenBudapest_1', 19.053889, 47.500833, 262, 0, 57, 106, 96, 'Q338665'),
 ("Heroes' Square", 'HeroesSquare_1', 19.078291, 47.515145, '313m', 0, 108, 54, 36, 'Q299973'),
 ('Museum of Fine Arts, Budapest', 'HeroesMuseum_1', 19.076480, 47.515514, '43m', 0, 113, 90, 26, "none: beside Heroes' Square"),
 ('Hall of Arts, Budapest', 'HeroesMuseum_1', 19.078951, 47.513879, '223m', 0, 113, 90, 26, "none: beside Heroes' Square"),
 ('East station, Budapest', 'KeletiStation_1', 19.083611, 47.500556, 262, 0, 90, 212, 43, 'Q841167'),
 ('West station, Budapest', 'NyugatiStation_1', 19.056881, 47.510460, '309.6m', 0, 74, 150, 32, 'Q522868'),
 ('Great Synagogue, Budapest', 'SynagogueBudapest_1', 19.0607, 47.4959, 290, 0, 29, 78, 41, 'Q754397; the way it looks is a guess'),
 ('Great Market Hall', 'MarketHallBudapest_1', 19.0588, 47.48669, '217.6m', 0, 62, 156, 41, 'Q195344'),
 ('Citadella', 'Citadella_1', 19.04639, 47.48694, '-35m', 0, 222, 54, 14, 'Q206170'),
 ('Hungarian State Opera', 'OperaBudapest_1', 19.05833, 47.50278, '43m', 0, 47, 103, 29, 'Q36833'),
]
BUDAPEST_BRIDGES = [
 ('Széchenyi Chain Bridge', 'ChainBridge_1', 19.043711, 47.498984, 355, 1, 'Q465534'), ('Elisabeth Bridge', 'ElisabethBridge_1', 19.049040, 47.490851, 231, 1, '; the one of 1903'), ('Franz Joseph Bridge', 'LibertyBridge_1', 19.054949, 47.485793, 291, 3, '; since 1946 Liberty Bridge'),
 ('Margaret Bridge, west', 'MargaretBridgeWest_1', 19.042173, 47.514754, 255, 3, 'Q916120'), ('Margaret Bridge, east', 'MargaretBridgeEast_1', 19.045259, 47.514135, 201, 3, 'Q916120'),
]
BUDAPEST_GROUNDS = [
 ('Kossuth Square', 'square', 19.0470, 47.5071, 88, 0, 260, 90), ("Heroes' Square, ground", 'square', 19.0776, 47.5149, 43, 0, 190, 150), ('City Park', 'grove', 19.0830, 47.5175, 43, 0, 700, 800), ('Gellért Hill', 'grove', 19.0455, 47.4880, -55, 0, 620, 420), ('Castle, gardens to the river', 'grove', 19.0413, 47.4970, -62, 0, 420, 70), ('Castle, west slope', 'grove', 19.0372, 47.4958, -62, 0, 420, 80), ('Trinity Square', 'square', 19.0341, 47.5022, 30, 0, 90, 60), ('Szabadság tér', 'lawn', 19.0502, 47.5040, 88, 0, 210, 130), ('Margaret Island', 'grove', 19.0475, 47.5250, 62, 0, 1900, 330),
]
def to(lon, lat, way, d): t = math.radians(way); return lon + d * math.sin(t) / (111320 * math.cos(math.radians(lat))), lat + d * math.cos(t) / 111200       # d metres on in a compass direction
WARSAW = [
 ("St John's Cathedral, Warsaw", 'StJohnWarsaw_1', 21.013611, 52.248889, 232, 0, 33, 63, 42, 'Q648754'),
 ('Holy Cross Church, Warsaw', 'HolyCrossWarsaw_1', 21.016667, 52.238611, 72, 0, 31, 74, 54, 'Q1440735'),
 ("St Anne's, Warsaw", 'StAnneWarsaw_1', 21.014218, 52.246189, 262, 0, 24, 62, 28, 'Q1798910'),
 ('Church of the Saviour, Warsaw', 'SaviourWarsaw_1', 21.0179, 52.2200, 262, 0, 40, 58, 87, 'none: general knowledge'),
 ("St Florian's, Warsaw", 'StFlorianWarsaw_1', 21.0321, 52.2512, 232, 0, 31, 63, 75, 'none: general knowledge'),
 ('Saxon Palace', 'SaxonPalace_1', 21.011389, 52.241111, 72, 0, 158, 48, 22, 'Q1393493'),
 ('Grand Theatre, Warsaw', 'GrandTheatreWarsaw_1', 21.011, 52.243, 165, 0, 202, 78, 36, 'Q376169'),
 ("Sigismund's Column", 'SigismundsColumn_1', 21.013389, 52.24725, 165, 12, 10, 10, 23, 'Q958585'),
 ("Viceroy's Palace, Warsaw", 'NamiestnikowskiPalace_1', 21.015833, 52.242778, 252, 0, 72, 72, 22, 'Q608932'),
 ('Krasiński Palace', 'KrasinskiPalace_1', 21.003889, 52.249167, 75, 0, 80, 26, 25, 'Q1760658'),
 ('Wilanów Palace', 'WilanowPalace_1', 21.090278, 52.165278, 262, 0, 86, 98, 31, 'Q47473'),
 ('Łazienki Palace', 'Lazienki_1', 21.03582, 52.21512, 165, 0, 68, 32, 17, 'Q345276'),
 ('New main station, Warsaw', 'MainStationWarsaw_1', 21.0060, 52.2293, 162, 0, 180, 64, 21, 'none: general knowledge'),
 ("St Alexander's, Warsaw", 'StAlexanderWarsaw_1', 21.0227, 52.2293, 345, 0, 36, 46, 47, 'none: general knowledge'),
 ('Evangelical Church, Warsaw', 'EvangelicalWarsaw_1', 21.0108, 52.2393, 345, 0, 46, 46, 58, 'none: general knowledge'),
 ('Telephone building, Warsaw', 'TelephoneWarsaw_1', 21.0042, 52.2362, 72, 0, 26, 22, 51, 'none: general knowledge'),
 ('St Mary Magdalene, Praga', 'MaryMagdalenePraga_1', 21.0343, 52.2554, 255, 0, 27, 40, 38, 'none: general knowledge'),
 ('Polytechnic, Warsaw', 'PolytechnicWarsaw_1', 21.010556, 52.220278, 100, 0, 94, 86, 26, 'Q1718656'),
 ('National Museum, Warsaw', 'MuseumWarsaw_1', 21.0249, 52.2317, 162, 0, 151, 71, 17, 'none: general knowledge'),
 ('Citadel, southern gate', 'CitadelGateWarsaw_1', 21.0, 52.2632, 200, 0, 48, 13, 13, 'Q206212'),
]
WARSAW_BRIDGES = []
WARSAW_GROUNDS = [
 ('Piłsudski Square', 'square', 21.0124, 52.2414, 90, 0, 150, 120), ('Saxon Garden', 'grove', 21.0085, 52.2408, 0, 0, 380, 270), ('Castle Square', 'square', 21.0135, 52.2473, 60, 0, 90, 70), ('Theatre Square', 'square', 21.0113, 52.2437, 0, 0, 160, 60), ('Łazienki Park', 'grove', 21.0340, 52.2145, 75, 0, 1100, 640), ('Krasiński Garden', 'grove', 21.0015, 52.2488, 0, 0, 270, 240), ('Wilanów, garden', 'grove', 21.0925, 52.1660, 80, 0, 420, 230), ('Citadel, slopes', 'lawn', 21.0010, 52.2650, 30, 0, 620, 460),
]
LENINGRAD = [
 ('Winter Palace', 'WinterPalace_1', 30.314491, 59.940479, '43.4m', 0, 212, 154, 38, 'Q182147'),
 ('General Staff', 'GeneralStaff_1', 30.316794, 59.938394, '223.4m', 0, 396, 124, 38, 'Q2622043'),
 ('Alexander Column', 'AlexanderColumn_1', 30.315833, 59.939167, '43.4m', 25, 10, 10, 48, 'Q907366'),
 ('Admiralty', 'Admiralty_1', 30.307811, 59.937962, '45m', 0, 408, 170, 73, 'Q359185'),
 ("St Isaac's Cathedral", 'StIsaac_1', 30.30595, 59.934047, 155, 0, 107, 103, 102, 'Q215423'),
 ('Kazan Cathedral, Leningrad', 'KazanCathedral_1', 30.324594, 59.934228, '175m', 0, 121, 106, 72, 'Q404571'),
 ('Saviour on the Blood', 'SaviourOnBlood_1', 30.328611, 59.94, '272m', 0, 30, 56, 77, 'Q215208'),
 ('Peter and Paul Cathedral', 'PeterPaulCathedral_1', 30.316667, 59.950278, 258, 0, 30, 66, 123, 'Q736587'),
 ('Peter and Paul Fortress', 'PeterPaulFortress_1', 30.316667, 59.95, '28m', 0, 690, 322, 15, 'Q38646'),
 ('Smolny', 'Smolny_1', 30.395, 59.948611, 255, 0, 184, 122, 81, 'Q2330130'),
 ('Old Exchange and rostral columns', 'ExchangeLeningrad_1', 30.30452, 59.943556, 75, 0, 113, 126, 32, 'Q2367636'),
 ('Mosque, Leningrad', 'MosqueLeningrad_1', 30.3239, 59.9551, 165, 0, 34, 43, 49, 'none: general knowledge'),
 ('Trinity Cathedral, Leningrad', 'TrinityCathedral_1', 30.306, 59.9165, 270, 0, 72, 82, 80, 'Q762242'),
 ('Naval Cathedral', 'NavalCathedral_1', 30.3000, 59.9223, 262, 0, 46, 46, 51, 'none: general knowledge'),
 ('Kunstkamera', 'Kunstkamera_1', 30.304444, 59.941667, '45m', 0, 98, 22, 46, 'Q1277585'),
 ("St Michael's Castle", 'StMichaelsCastle_1', 30.337639, 59.940417, 178, 0, 92, 95, 60, 'Q2000542'),
 ('Narva Gate', 'NarvaGate_1', 30.273823, 59.900842, 30, 40, 29, 14, 30, 'Q867321'),
 ('Pushkin Theatre, Leningrad', 'Alexandrinsky_1', 30.336314, 59.931775, '175m', 0, 77, 91, 31, 'Q1186567'),
 ('Moscow station, Leningrad', 'MoscowStation_1', 30.362917, 59.927792, '199m', 0, 112, 192, 38, 'Q139318'),
 ('Mariinsky Theatre', 'Mariinsky_1', 30.296111, 59.925556, 250, 0, 88, 64, 28, 'Q207028'),
]
LENINGRAD_BRIDGES = [('Palace Bridge', 'PalaceBridge_1', 30.308297, 59.941064, 420, 5, 'Q148970'), ('Trinity Bridge', 'TrinityBridge_1', 30.327683, 59.948642, 565, 9, 'Q2060757'), ('Lieutenant Schmidt Bridge', 'SchmidtBridge_1', 30.289505, 59.935054, 334, 7, 'Q649396')]
LENINGRAD_GROUNDS = [
 ('Palace Square', 'square', 30.3160, 59.9390, 43, 0, 290, 150), ('Admiralty Garden', 'grove', 30.3090, 59.9361, 45, 0, 430, 90), ('Field of Mars', 'lawn', 30.3318, 59.9436, 175, 0, 260, 330), ('Summer Garden', 'grove', 30.3357, 59.9448, 100, 0, 480, 200), ("St Isaac's Square", 'square', 30.3085, 59.9318, 105, 0, 200, 110), ("St Isaac's, garden", 'grove', 30.3038, 59.9355, 45, 0, 140, 130), ('Fortress, ground', 'gravel', 30.3145, 59.9500, 28, 0, 420, 150), ('Point of the island', 'square', 30.3062, 59.9440, 90, 0, 150, 60), ('Kazan Square', 'lawn', 30.3246, 59.9348, 175, 0, 80, 40), ('Michael Garden', 'grove', 30.3315, 59.9405, 5, 0, 330, 220),
]
COLOGNE = [
 ('Cologne Cathedral', 'CologneCathedral_1', 6.958333, 50.941389, '259m', 0, 90, 148, 157, 'Q4176'),
 ('Great St Martin', 'GreatStMartin_1', 6.961839, 50.938492, '259m', 0, 46, 72, 75, 'Q564520'),
 ('Cologne main station', 'CologneStation_1', 6.960685, 50.941742, '-28m', 0, 253, 112, 40, 'Q1954'),
 ('Town hall, Cologne', 'TownHallCologne_1', 6.9593, 50.938, 262, 0, 50, 26, 61, 'Q323556'),
 ('St Gereon', 'StGereon_1', 6.9458, 50.9431, 268, 0, 25, 54, 48, 'none: general knowledge'),
 ('St Maria im Kapitol', 'StMariaKapitol_1', 6.958611, 50.934639, 268, 0, 46, 84, 28, 'Q598352'),
 ('Holy Apostles, Cologne', 'StApostelnCologne_1', 6.9374, 50.9366, 268, 0, 42, 78, 67, 'none: general knowledge'),
 ('St Kunibert', 'StKunibertCologne_1', 6.9622, 50.9468, 262, 0, 32, 70, 60, 'none: general knowledge'),
 ('Fair tower, Deutz', 'FairTowerCologne_1', 6.9762, 50.9465, 255, 0, 212, 100, 80, 'none: general knowledge'),
 ('Hansa tower', 'HansaTower_1', 6.9480, 50.9462, 45, 0, 84, 62, 65, 'none: general knowledge'),
]
COLOGNE_BRIDGES = [('Hohenzollern Bridge', 'HohenzollernBridge_1', 6.965772, 50.941382, 243, 3, 'Q696762', 29), ('Suspension bridge, Deutz', 'DeutzBridge_1', 6.965666, 50.936318, 448, 1, 'Q316976')]
COLOGNE_GROUNDS = [('Cathedral square', 'square', 6.9572, 50.9412, -11, 0, 190, 130), ('Rhine gardens', 'lawn', 6.9632, 50.9385, 78, 0, 330, 34), ('Fair grounds, Rhine park', 'grove', 6.9735, 50.9475, 75, 0, 600, 130)]
MADRID = [
 ('Royal Palace, Madrid', 'RoyalPalaceMadrid_1', *to(-3.714312, 40.417955, 178, 46), 178, 0, 146, 232, 52, 'Q171517'),
 ('Palace of Communications, Madrid', 'CibelesPalace_1', -3.6915, 40.4189, 300, 0, 134, 92, 70, 'Q1849031'),
 ('Puerta de Alcalá', 'PuertaDeAlcala_1', -3.688727, 40.420024, 262, 40, 53, 13, 22, 'Q1140634'),
 ('Prado', 'Prado_1', -3.692222, 40.413889, '241.7m', 0, 198, 56, 26, 'Q160112'),
 ('Telefónica', 'Telefonica_1', -3.701903, 40.420389, 195, 0, 53, 45, 89, 'Q2092717'),
 ('Plaza Mayor, Madrid', 'PlazaMayor_1', -3.707381, 40.415456, 172, 0, 154, 118, 41, 'Q1123493'),
 ('Atocha station', 'AtochaStation_1', -3.6908, 40.4068, 330, 0, 80, 160, 28, 'Q23093'),
 ('San Francisco el Grande', 'SanFrancisco_1', -3.714391, 40.410478, 60, 0, 57, 62, 60, 'Q2473884'),
 ('Las Ventas', 'LasVentas_1', -3.663278, 40.432083, 235, 0, 112, 118, 31, 'Q756621'),
 ('Metropolis building', 'Metropolis_1', -3.697467, 40.418778, 265, 0, 44, 45, 54, 'Q465250'),
 ('Casa de Correos', 'CasaDeCorreos_1', -3.7035, 40.4166, 8, 0, 60, 62, 35, 'none: general knowledge'),
 ('Bank of Spain', 'BankOfSpain_1', -3.6948, 40.4184, 85, 0, 113, 83, 25, 'none: general knowledge'),
 ('Teatro Real', 'TeatroReal_1', -3.71037, 40.41824, 265, 0, 68, 102, 33, 'Q211250'),
]
MADRID_BRIDGES = []
MADRID_GROUNDS = [
 ('Retiro', 'grove', -3.6830, 40.4150, 75, 0, 1250, 850), ('Plaza de Oriente', 'lawn', -3.7123, 40.4183, 80, 0, 190, 110), ('Campo del Moro', 'grove', -3.7186, 40.4180, 80, 0, 520, 330), ('Plaza de la Armería', 'square', -3.7143, 40.4166, 0, 0, 110, 90), ('Botanical garden, Madrid', 'grove', -3.6910, 40.4112, 72, 0, 300, 170), ('Plaza de Cibeles', 'square', -3.6931, 40.4194, 0, 0, 90, 80), ('Puerta del Sol', 'square', -3.7036, 40.4170, 0, 0, 130, 50), ('Paseo del Prado', 'grove', -3.6935, 40.4155, 62, 0, 700, 40),
]
BARCELONA = [
 ('Barcelona Cathedral', 'BarcelonaCathedral_1', 2.176389, 41.383889, '211.5m', 0, 62, 94, 80, 'Q17155'),
 ('Santa Maria del Mar', 'SantaMariaDelMar_1', 2.181944, 41.383611, 235, 0, 36, 86, 39, 'Q908802'),
 ('Arc de Triomf, Barcelona', 'ArcDeTriomf_1', 2.180556, 41.391111, 320, 40, 30, 14, 30, 'Q631075'),
 ('Palau Nacional', 'PalauNacional_1', 2.153306, 41.368333, 25, 0, 183, 134, 66, 'Q2341107'),
 ('Columbus Monument, Barcelona', 'ColumbusBarcelona_1', 2.177761, 41.375803, 150, 30, 20, 20, 60, 'Q2288815'),
 ('Sagrada Família, as far as it stood', 'SagradaFamilia_1', *to(2.17433, 41.40369, 45, 36), '121.5m', 0, 100, 70, 107, 'Q48435'),
 ('Casa Milà', 'CasaMila_1', 2.161667, 41.395278, '211.5m', 0, 60, 50, 34, 'Q207870'),
 ('Cable tower Jaume I', 'CableTowerBarcelona_1', 2.180121, 41.372083, 130, 25, 17, 17, 107, 'Q2736529'),
 ('Montjuïc Castle', 'Montjuic_1', 2.16617, 41.36342, 150, 0, 242, 142, 24, 'Q2500125'),
 ('França station', 'FrancaStation_1', 2.186611, 41.384319, '233m', 0, 94, 208, 23, 'Q800449'),
]
BARCELONA_BRIDGES = []
BARCELONA_GROUNDS = [
 ('Ciutadella', 'grove', 2.1868, 41.3882, -58, 0, 620, 430), ('Plaça de Catalunya', 'square', 2.1701, 41.3870, 32, 0, 170, 150), ('Montjuïc', 'grove', 2.1600, 41.3655, 10, 0, 1300, 560), ('Avenue below the Palau Nacional', 'gravel', 2.1510, 41.3715, 55, 0, 480, 70), ("Cathedral's square, Barcelona", 'square', 2.1755, 41.3848, 32, 0, 120, 50), ('Sagrada Família, building ground', 'gravel', 2.1743, 41.4036, 32, 0, 110, 110),
]
ATHENS = [
 ('Acropolis', 'Acropolis_1', 23.726464, 37.971725, 180, 0, 272, 116, 19, 'Q10288, the Parthenon'),
 ('Temple of Hephaestus', 'Hephaisteion_1', 23.721392, 37.975617, 180, 25, 35, 17, 11, 'Q756824'),
 ('Temple of Olympian Zeus', 'Olympieion_1', 23.733078, 37.969372, 180, 0, 112, 44, 19, 'Q1123019'),
 ('Odeon of Herodes Atticus', 'OdeonHerodes_1', *to(23.724524, 37.970843, 200, 10), 200, 0, 93, 51, 28, 'Q1328165'),
 ('Panathenaic Stadium', 'PanathenaicStadium_1', *to(23.741111, 37.968333, 128, 30), 308, 0, 92, 236, 19, 'Q208811'),
 ('Academy of Athens', 'AcademyAthens_1', 23.734167, 37.98, '307.2m', 0, 70, 50, 23, 'Q414403'),
 ('Old Royal Palace, Athens', 'RoyalPalaceAthens_1', 23.736944, 37.975278, 262, 0, 84, 84, 27, 'Q7084890'),
 ('Zappeion', 'Zappeion_1', 23.736389, 37.971389, 188, 0, 98, 75, 17, 'Q147478'),
 ('Metropolitan Cathedral of Athens', 'MetropolisAthens_1', 23.73, 37.975278, 265, 0, 28, 42, 37, 'Q981372'),
 ("St George's on Lycabettus", 'Lycabettus_1', 23.7431, 37.9819, 250, 15, 28, 18, 9, 'none: general knowledge'),
 ("Hadrian's Arch, Athens", 'HadriansArch_1', 23.732, 37.970167, 295, 25, 15, 5, 18, 'Q1567576'),
]
ATHENS_BRIDGES = []
ATHENS_GROUNDS = [
 ('National Garden', 'grove', 23.7382, 37.9735, 95, 0, 420, 330), ('Constitution Square', 'square', 23.7349, 37.9754, 95, 0, 110, 110), ('Acropolis, slopes', 'lawn', 23.7264, 37.9716, 9, 0, 420, 270), ('Philopappos', 'grove', 23.7212, 37.9680, 60, 0, 700, 420), ('Lycabettus', 'grove', 23.7440, 37.9825, 35, 0, 620, 420), ('Agora', 'gravel', 23.7227, 37.9752, 9, 0, 300, 230), ('Olympieion, ground', 'lawn', 23.7332, 37.9693, 9, 0, 230, 150), ('Zappeion, garden', 'grove', 23.7372, 37.9707, 9, 0, 330, 90),
]
WALL = [(28.9213, 40.9893), (28.9226, 40.9932), (28.9216, 41.0000), (28.9216, 41.0057), (28.9228, 41.0113), (28.9248, 41.0190), (28.9300, 41.0235), (28.9378, 41.0288), (28.9402, 41.0337), (28.9440, 41.0388)]          # the gates from the Marmara to the Golden Horn; general knowledge, they agree with the roads of the map
def landwalls():
    out = []; c = WALL[0]; o = project(*c); q = [(p[0] - o[0], p[1] - o[1]) for p in (project(*w) for w in WALL)]
    for a, b in zip(q, q[1:]):
        L = math.dist(a, b); n = round(L / 54.5); t = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])) + 180
        for k in range(n):
            f = (k + .5) / n; x, y = a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f
            if math.dist((x, y), q[1]) < 95: continue                   # there stands Yedikule
            out.append((f'Land walls of Theodosius {len(out) + 1}', 'LandWall' + 'ABACBABCAB'[(len(out) * 7) % 10] + '_1', *at(c, x, y), f'{t:.1f}m', 0, 56, 50, 19, 'between the gates'))
    return out
ISTANBUL = [
 ('Hagia Sophia', 'HagiaSophia_1', 28.98, 41.008333, 303, 0, 92, 92, 60, 'Q12506'),
 ('Sultan Ahmed Mosque', 'SultanAhmed_1', *to(28.976825, 41.005385, 323, 27), 323, 0, 74, 124, 64, 'Q80541'),
 ('Süleymaniye Mosque', 'Suleymaniye_1', *to(28.963889, 41.016111, 325, 25), 325, 0, 70, 115, 74, 'Q178643'),
 ('New Mosque, Istanbul', 'YeniMosque_1', *to(28.972141, 41.016875, 318, 17), 318, 0, 48, 77, 52, 'Q911720'),
 ('Fatih Mosque', 'FatihMosque_1', *to(28.949722, 41.019722, 325, 23), 325, 0, 64, 104, 58, 'Q756189'),
 ('Beyazıt Mosque', 'BeyazitMosque_1', *to(28.9653, 41.0102, 325, 17), 325, 0, 73, 75, 48, 'none: general knowledge'),
 ('Şehzade Mosque', 'SehzadeMosque_1', *to(28.957175, 41.013794, 325, 18), 325, 0, 50, 78, 55, 'Q644677'),
 ('Dolmabahçe Mosque', 'BosporusMosque_1', 28.995289, 41.036728, 328, 0, 29, 27, 40, 'Q2086068'),
 ('Ortaköy Mosque', 'BosporusMosque_1', 29.026809, 41.047331, 328, 0, 29, 27, 40, 'Q176380'),
 ('Galata Tower', 'GalataTower_1', 28.974153, 41.025632, 180, 14, 19, 19, 63, 'Q91274'),
 ('Beyazıt Tower', 'BeyazitTower_1', 28.9640, 41.0128, 180, 30, 14, 14, 85, 'none: general knowledge'),
 ('Dolmabahçe Palace', 'Dolmabahce_1', 29.001667, 41.039444, 145, 0, 412, 60, 33, 'Q274141'),
 ("Maiden's Tower", 'MaidensTower_1', 29.004167, 41.021111, 250, 0, 32, 22, 24, 'Q848397'),
 ('Topkapı Palace', 'Topkapi_1', 28.984, 41.013, 205, 0, 182, 238, 42, 'Q170495'),
 ('Aqueduct of Valens', 'ValensAqueduct_1', 28.95548, 41.01603, 215, 0, 600, 6, 22, 'Q952924'),
 ('Yedikule', 'Yedikule_1', 28.9228, 40.9932, 262, 0, 130, 126, 22, 'none: general knowledge'),
 ('Haydarpaşa station', 'Haydarpasa_1', 29.018602, 40.996138, 235, 0, 82, 80, 45, 'Q800973'),
 ('Rumeli Hisarı', 'RumeliHisari_1', 29.056111, 41.084722, 100, 0, 160, 146, 30, 'Q90801'),
 ('Grand Bazaar', 'GrandBazaar_1', 28.967933, 41.010581, 190, 0, 220, 150, 10, 'Q505954'),
 ('Obelisk of Theodosius', 'ObeliskTheodosius_1', 28.975389, 41.006056, 130, 20, 6, 6, 26, 'Q763854'),
] + landwalls()
ISTANBUL_BRIDGES = [('Galata Bridge', 'GalataBridge_1', 28.973191, 41.020047, 471, 18, 'Q81523; the floating one of 1912')]
ISTANBUL_GROUNDS = [
 ('Hippodrome', 'lawn', 28.9757, 41.0060, 62, 0, 330, 70), ('Before Hagia Sophia', 'square', 28.9785, 41.0071, 60, 0, 170, 100), ('Gülhane, gardens of the palace', 'grove', 28.9808, 41.0135, 75, 0, 620, 170), ('Seraglio Point', 'grove', 28.9862, 41.0150, 110, 0, 460, 160), ('Beyazıt Square', 'square', 28.9645, 41.0108, 10, 0, 160, 110), ('Süleymaniye, court', 'square', 28.9642, 41.0159, 45, 0, 210, 140), ('Court of Fatih', 'square', 28.9499, 41.0194, 45, 0, 220, 200), ('Dolmabahçe, garden', 'grove', 29.0000, 41.0402, 45, 0, 420, 60),
]
CAIRO = [
 ('Great Pyramid of Giza', 'PyramidKhufu_1', 31.13422, 29.97915, 180, 60, 230, 230, 139, 'Q37200'),
 ('Pyramid of Khafre', 'PyramidKhafre_1', 31.130972, 29.976, 180, 60, 215, 215, 136, 'Q208358'),
 ('Pyramid of Menkaure', 'PyramidMenkaure_1', 31.128333, 29.9725, 180, 50, 104, 104, 62, 'Q238623'),
 ('Pyramids of the queens, Khufu', 'PyramidsQueens_1', 31.13605, 29.9786, 90, 20, 160, 48, 27, 'beside Q37200'),
 ('Pyramids of the queens, Menkaure', 'PyramidsQueens_1', 31.1283, 29.97165, 180, 20, 160, 48, 27, 'beside Q238623'),
 ('Great Sphinx of Giza', 'Sphinx_1', 31.13768, 29.97527, 90, 30, 44, 140, 16, 'Q130958'),
 ('Cairo Citadel', 'CitadelCairo_1', 31.2614, 30.0294, 180, 0, 446, 316, 16, 'Q1988240'),
 ('Mosque of Muhammad Ali', 'MuhammadAli_1', *to(31.259722, 30.028611, 316, 17), 316, 0, 50, 77, 82, 'Q652046'),
 ('Sultan Hasan', 'SultanHasan_1', 31.2567, 30.0319, 316, 0, 65, 143, 81, 'Q1430119'),
 ("Al-Rifa'i Mosque", 'RifaiMosque_1', 31.256737, 30.032838, 316, 0, 73, 97, 64, 'Q311441'),
 ('Al-Azhar Mosque', 'AlAzhar_1', 31.262696, 30.045726, 316, 0, 85, 113, 50, 'Q312342'),
 ('Al-Hakim Mosque', 'AlHakim_1', 31.263889, 30.054444, 316, 0, 123, 124, 44, 'Q775838'),
 ('Mosque of Ibn Tulun', 'IbnTulun_1', 31.249528, 30.02875, 316, 0, 162, 182, 40, 'Q915413'),
 ('Egyptian Museum', 'EgyptianMuseum_1', 31.233333, 30.047778, 175, 0, 126, 90, 27, 'Q201219'),
 ('Bab Zuweila', 'BabZuweila_1', 31.2578, 30.0428, 180, 10, 28, 24, 52, 'Q2041270'),
 ('Abdeen Palace', 'AbdeenPalace_1', 31.2483, 30.0417, 265, 0, 142, 102, 20, 'Q307747'),
 ('Cairo station', 'CairoStation_1', 31.247222, 30.063611, 170, 0, 112, 188, 39, 'Q633754'),
 ('Qasr el-Nil Bridge', 'QasrElNilBridge_1', 31.229667, 30.043742, 190, 0, 404, 29, 14, 'Q1973889; not on the map, so it stands there like a building'),
]
CAIRO_BRIDGES = []
CAIRO_GROUNDS = [
 ('Giza, plateau', 'gravel', 31.1318, 29.9762, -45, 0, 1250, 760), ('Giza, before the Sphinx', 'gravel', 31.1385, 29.9755, 90, 0, 420, 260), ('Citadel, ground', 'gravel', 31.2614, 30.0294, 0, 0, 380, 220), ('Ezbekiya Garden', 'grove', 31.2468, 30.0520, 10, 0, 250, 230), ('Square below the Citadel', 'square', 31.2570, 30.0307, 45, 0, 160, 110), ('Abdeen Square', 'square', 31.2466, 30.0416, 90, 0, 220, 120), ('Museum, garden', 'grove', 31.2333, 30.0469, 0, 0, 130, 60),
]
OLDCITY = [(35.2277, 31.7765), (35.2261, 31.7790), (35.2263, 31.7793), (35.2305, 31.7816), (35.2337, 31.7830), (35.2372, 31.7827), (35.2369, 31.7808), (35.2371, 31.7759), (35.2339, 31.7747), (35.2318, 31.7733), (35.2295, 31.7729), (35.2281, 31.7723), (35.2276, 31.7748)]        # the walls of Jerusalem, clockwise from the Jaffa Gate: its gates from Wikidata, the corners from general knowledge
OLDGATES = {'Jaffa Gate': (35.227694, 31.776528), "Herod's Gate": (35.23375, 31.783), "Lions' Gate": (35.236944, 31.780833), 'Zion Gate': (35.229517, 31.772864), 'Dung Gate': (35.233889, 31.774722), 'New Gate': (35.226278, 31.779306)}
def oldcity():
    out = []; c = OLDCITY[0]; o = project(*c); flat = lambda w: (project(*w)[0] - o[0], project(*w)[1] - o[1]); q = [flat(w) for w in OLDCITY]; left = {n: flat(w) for n, w in OLDGATES.items()}
    for a, b in zip(q, q[1:] + q[:1]):
        L = math.dist(a, b); n = max(1, round(L / 32.5)); t = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0])) + 180
        for k in range(n):
            f = (k + .5) / n; p = a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f
            if math.dist(p, flat((35.2305, 31.781639))) < 24 or math.dist(p, flat((35.227778, 31.776111))) < 42: continue       # there stand the Damascus Gate and the citadel
            g = [n for n, w in left.items() if math.dist(p, w) < 19]
            for n_ in g: del left[n_]
            out.append((g[0] if g else f'Walls of Jerusalem {len(out) + 1}', 'JerusalemGate_1' if g else 'JerusalemWall' + 'AAB'[len(out) % 3] + '_1', *at(c, *p), f'{t:.1f}m', 0, 33, 8, 14, 'between the gates, Q2918723'))
    return out
EAST = [
 ('Dome of the Rock', 'DomeOfTheRock_1', 35.235278, 31.778056, 351, 0, 156, 132, 38, 'Q172077'),
 ('Al-Aqsa Mosque', 'AlAqsa_1', 35.235833, 31.776111, 351, 0, 64, 82, 34, 'Q12192963'),
 ('Church of the Holy Sepulchre', 'HolySepulchre_1', 35.22975, 31.778444, 178, 0, 60, 51, 34, 'Q187702'),
 ('Damascus Gate', 'DamascusGate_1', 35.2305, 31.781639, 330, 0, 35, 14, 16, 'Q947597'),
 ('Tower of David', 'TowerOfDavid_1', 35.227778, 31.776111, 180, 0, 59, 67, 34, 'Q1177765'),
 ('YMCA, Jerusalem', 'YmcaJerusalem_1', 35.221342, 31.774175, 85, 0, 89, 24, 46, 'Q6185163'),
 ('King David Hotel', 'KingDavidHotel_1', 35.222222, 31.774444, 265, 0, 113, 31, 21, 'Q1375672'),
 ('Umayyad Mosque', 'UmayyadMosque_1', 36.306667, 33.511389, 178, 0, 158, 103, 77, 'Q183562'),
 ('Al-Kadhimiya Mosque', 'Kadhimain_1', 44.33796, 33.37997, 200, 0, 124, 133, 35, 'Q154116'),
 ('Citadel of Qaitbay', 'Qaitbay_1', 29.8852, 31.213, 190, 0, 148, 126, 21, 'Q1938065'),
 ('Red Castle of Tripoli', 'RedCastle_1', 13.1804, 32.8961, 150, 0, 123, 128, 22, 'Q11283904'),
 ('Al-Zaytuna Mosque', 'Zitouna_1', 10.171111, 36.797222, 330, 0, 70, 100, 45, 'Q1291779'),
] + oldcity()
EAST_BRIDGES = []
EAST_GROUNDS = [
 ('Haram, court', 'square', 35.2356, 31.7780, 99, 0, 460, 270), ('Mount of Olives', 'grove', 35.2425, 31.7790, 80, 0, 700, 260), ('Damascus, before the mosque', 'square', 36.3055, 33.5115, 90, 0, 60, 40),
]
EUROPE = [                                                              # one to three of what every other great town is known by; the ways are read off the streets as far as the town is known, else general knowledge
 ("St Mary's, Danzig", 'MarienkircheDanzig_1', 18.653497, 54.349842, 285, 0, 67, 118, 81, 'Q933903'),
 ('Main town hall, Danzig', 'RathausDanzig_1', 18.65285, 54.34855, 15, 0, 46, 34, 82, 'none: general knowledge'),
 ('Crane Gate, Danzig', 'Krantor_1', 18.6575, 54.350556, 100, 0, 24, 15, 33, 'Q253930'),
 ('Königsberg Castle', 'KoenigsbergCastle_1', 20.509558, 54.710342, 180, 0, 131, 88, 88, 'Q571409'),
 ('Königsberg Cathedral', 'KoenigsbergCathedral_1', 20.511667, 54.706389, 265, 0, 32, 89, 58, 'Q225459'),
 ("St Mary's, Kraków", 'StMaryKrakow_1', 19.939167, 50.061667, 290, 0, 30, 80, 81, 'Q1143171'),
 ('Cloth Hall, Kraków', 'ClothHallKrakow_1', 19.937384, 50.061678, 290, 0, 102, 40, 22, 'Q1072350'),
 ("St George's Cathedral, Lwów", 'StGeorgeLwow_1', 24.013056, 49.838611, 290, 0, 30, 48, 56, 'Q1774485'),
 ('Opera, Lwów', 'OperaLwow_1', 24.026178, 49.843989, 165, 0, 47, 96, 42, 'Q1246092'),
 ('Station, Lwów', 'StationLwow_1', 23.994517, 49.839803, 65, 0, 172, 169, 30, 'Q801139'),
 ('Cathedral, Wilno', 'CathedralWilno_1', 25.287878, 54.685889, 265, 0, 34, 125, 57, 'Q1281237'),
 ('Castle tower, Wilno', 'GediminasTower_1', 25.290685, 54.686759, 180, 0, 15, 15, 21, 'Q1497616'),
 ("St Peter's, Riga", 'StPeterRiga_1', 24.109444, 56.9475, 290, 0, 37, 85, 123, 'Q727809'),
 ('Riga Cathedral', 'CathedralRiga_1', 24.104444, 56.949167, 290, 0, 45, 88, 90, 'Q1133059'),
 ("St Olaf's, Tallinn", 'StOlafTallinn_1', 24.747778, 59.441389, 275, 0, 29, 84, 124, 'Q834511'),
 ('Alexander Nevsky Cathedral, Tallinn', 'NevskyTallinn_1', 24.739444, 59.435833, 275, 0, 29, 39, 43, 'Q568214'),
 ('Helsinki Cathedral', 'HelsinkiCathedral_1', 24.952124, 60.170388, 175, 0, 92, 120, 62, 'Q738015'),
 ('Helsinki station', 'HelsinkiStation_1', 24.941449, 60.171048, 165, 0, 200, 200, 49, 'Q1044613'),
 ('Royal Palace, Stockholm', 'StockholmPalace_1', 18.071667, 59.326667, 75, 0, 212, 114, 28, 'Q750444'),
 ('City Hall, Stockholm', 'StockholmCityHall_1', 18.054722, 59.3275, 160, 0, 117, 69, 106, 'Q648483'),
 ('Riddarholm Church', 'Riddarholm_1', 18.064722, 59.324722, 280, 0, 28, 67, 87, 'Q657118'),
 ('Royal Palace, Oslo', 'PalaceOslo_1', 10.7275, 59.917222, 115, 0, 102, 39, 27, 'Q863932'),
 ('Akershus', 'Akershus_1', 10.736248, 59.906606, 200, 0, 124, 104, 42, 'Q644464'),
 ('Nidaros Cathedral, Trondheim', 'Nidaros_1', 10.3969, 63.4269, 280, 0, 52, 105, 98, 'Q215023'),
 ('Christiansborg, Copenhagen', 'Christiansborg_1', 12.578889, 55.675833, 35, 0, 112, 92, 106, 'Q940733'),
 ('City Hall, Copenhagen', 'TownHallCopenhagen_1', 12.570278, 55.675278, 330, 0, 68, 110, 106, 'Q2010247'),
 ("Frederik's Church, Copenhagen", 'FrederiksChurch_1', 12.589444, 55.685, 115, 0, 42, 68, 80, 'Q1321231'),
 ('Palace on the Dam, Amsterdam', 'PalaceAmsterdam_1', 4.891361, 52.373167, 85, 0, 82, 66, 54, 'Q1056152'),
 ('Westerkerk, Amsterdam', 'Westerkerk_1', 4.8839, 52.3745, 275, 0, 31, 65, 87, 'Q1130722'),
 ('Amsterdam Centraal', 'AmsterdamCentraal_1', 4.90016, 52.37895, 205, 0, 308, 103, 54, 'Q50719'),
 ('Rijksmuseum, Amsterdam', 'Rijksmuseum_1', 4.885278, 52.36, 40, 0, 137, 112, 60, 'Q190804'),
 ('St Lawrence, Rotterdam', 'LaurensRotterdam_1', 4.485, 51.921389, 265, 0, 50, 110, 66, 'Q922407'),
 ('White House, Rotterdam', 'WhiteHouseRotterdam_1', 4.49165, 51.91883, 180, 0, 22, 22, 46, 'none: general knowledge'),
 ('Dom, Utrecht', 'DomUtrecht_1', 5.1220, 52.09078, 265, 0, 50, 136, 112, 'Q936545'),
 ('Palace of Justice, Brussels', 'PalaceOfJusticeBrussels_1', 4.351667, 50.836667, 65, 0, 163, 163, 104, 'Q850537'),
 ('Town Hall, Brussels', 'TownHallBrussels_1', 4.351667, 50.846389, 35, 0, 62, 68, 96, 'Q1255327'),
 ('St Gudula, Brussels', 'StGudula_1', 4.360278, 50.847778, 290, 0, 52, 113, 69, 'Q269654'),
 ('Royal Palace, Brussels', 'PalaceBrussels_1', 4.362222, 50.841667, 330, 0, 132, 52, 36, 'Q635307'),
 ('Arcade of the Cinquantenaire, Brussels', 'Cinquantenaire_1', 4.392778, 50.840556, 290, 0, 182, 24, 45, 'Q1101790'),
 ('Cathedral, Antwerp', 'CathedralAntwerp_1', 4.40025, 51.220268, 285, 0, 68, 120, 123, 'Q5901'),
 ('Antwerp Central', 'StationAntwerp_1', 4.4214, 51.2163, 5, 0, 68, 206, 75, 'Q800398'),
 ('Cloth Hall, Ypres', 'ClothHallYpres_1', 2.8858, 50.8512, 170, 0, 135, 43, 72, 'Q1923610'),
 ("St Michael's, Hamburg", 'StMichaelHamburg_1', 9.978889, 53.548333, 270, 0, 53, 74, 132, 'Q674472'),
 ('St Nicholas, Hamburg', 'StNikolaiHamburg_1', 9.990556, 53.5475, 255, 0, 50, 100, 148, 'Q425622'),
 ('City Hall, Hamburg', 'TownHallHamburg_1', 9.99277, 53.55022, 325, 0, 113, 72, 112, 'Q3987'),
 ('Chilehaus, Hamburg', 'Chilehaus_1', 10.0016, 53.5482, 175, 0, 140, 68, 38, 'Q542783'),
 ('Frauenkirche, Munich', 'FrauenkircheMunich_1', 11.573616, 48.138579, 255, 0, 42, 110, 99, 'Q167193'),
 ('Theatine Church, Munich', 'Theatiner_1', 11.576389, 48.141944, 85, 0, 50, 76, 71, 'Q259799'),
 ('New Town Hall, Munich', 'TownHallMunich_1', 11.575833, 48.137778, 170, 0, 100, 92, 85, 'Q152979'),
 ('Frauenkirche, Dresden', 'FrauenkircheDresden_1', 13.741667, 51.051944, 180, 0, 45, 52, 91, 'Q157229'),
 ('Zwinger, Dresden', 'Zwinger_1', 13.733889, 51.053056, 235, 0, 208, 128, 33, 'Q155107'),
 ('Opera, Dresden', 'Semperoper_1', 13.735278, 51.054444, 120, 0, 70, 83, 47, 'Q127097'),
 ('Court Church, Dresden', 'HofkircheDresden_1', 13.73735, 51.05349, 45, 0, 41, 87, 86, 'Q666935'),
 ('Monument to the Battle of the Nations, Leipzig', 'Voelkerschlacht_1', 12.413056, 51.312222, 330, 0, 124, 124, 91, 'Q699448'),
 ('Leipzig station', 'StationLeipzig_1', 12.3820, 51.3462, 195, 0, 300, 213, 35, 'Q703916'),
 ('Breslau Cathedral', 'DomBreslau_1', 17.046581, 51.114174, 280, 0, 41, 99, 98, 'Q910211'),
 ('Town Hall, Breslau', 'TownHallBreslau_1', 17.031817, 51.109611, 180, 0, 82, 33, 66, 'Q910225'),
 ('Centennial Hall, Breslau', 'CentennialHall_1', 17.0772, 51.1069, 270, 0, 128, 128, 42, 'Q1211598, place read from general knowledge'),
 ('Cathedral, Frankfurt', 'DomFrankfurt_1', 8.685, 50.110556, 275, 0, 68, 86, 95, 'Q57341'),
 ('Frankfurt station', 'StationFrankfurt_1', 8.6620, 50.1070, 70, 0, 210, 211, 27, 'Q165368'),
 ('Castle, Nuremberg', 'CastleNuremberg_1', 11.0759, 49.4579, 175, 0, 176, 60, 41, 'Q707396'),
 ('St Lawrence, Nuremberg', 'StLorenz_1', 11.078702, 49.451, 265, 0, 35, 92, 80, 'Q707357'),
 ('Ulm Minster', 'UlmMinster_1', 9.9925, 48.398611, 265, 0, 51, 128, 162, 'Q44562'),
 ('Strasbourg Cathedral', 'StrasbourgCathedral_1', 7.751056, 48.58189, 300, 0, 60, 114, 142, 'Q745460'),
 ('Freiburg Minster', 'FreiburgMinster_1', 7.852222, 47.995556, 250, 0, 36, 132, 116, 'Q250212'),
 ('Reims Cathedral', 'ReimsCathedral_1', 4.034167, 49.253889, 240, 0, 62, 152, 84, 'Q206823'),
 ('Amiens Cathedral', 'AmiensCathedral_1', 2.3021, 49.89457, 290, 0, 72, 148, 112, 'Q106934'),
 ('Chartres Cathedral', 'ChartresCathedral_1', 1.487778, 48.447778, 225, 0, 66, 133, 113, 'Q180274'),
 ('Rouen Cathedral', 'RouenCathedral_1', 1.095, 49.4402, 280, 0, 57, 140, 151, 'Q476516'),
 ('Metz Cathedral', 'MetzCathedral_1', 6.175556, 49.120278, 210, 0, 48, 126, 88, 'Q671066'),
 ('Notre-Dame de la Garde, Marseille', 'NotreDameGarde_1', 5.371232, 43.28395, 280, 0, 44, 72, 70, 'Q975925'),
 ('Cathedral of the Major, Marseille', 'MajorMarseille_1', 5.364925, 43.299804, 190, 0, 52, 120, 70, 'Q1419757'),
 ('Notre-Dame de Fourvière, Lyon', 'Fourviere_1', 4.822556, 45.762292, 270, 0, 46, 84, 48, 'Q1516'),
 ('Palace of the Popes, Avignon', 'PalaisDesPapes_1', 4.8075, 43.9508, 280, 0, 120, 100, 48, 'Q143463'),
 ('Milan Cathedral', 'DuomoMilan_1', 9.1916, 45.4641, 285, 0, 94, 160, 108, 'Q18068'),
 ('Galleria, Milan', 'GalleriaMilan_1', 9.19, 45.465639, 165, 0, 106, 202, 47, 'Q51112'),
 ('Milan station', 'StationMilan_1', 9.2045, 45.4872, 215, 0, 207, 340, 53, 'Q801193'),
 ('Sforza Castle, Milan', 'Sforzesco_1', 9.179693, 45.471005, 130, 0, 200, 200, 71, 'Q23354'),
 ('Mole Antonelliana, Turin', 'MoleAntonelliana_1', 7.69324, 45.06898, 210, 0, 48, 48, 168, 'Q201902'),
 ("St Mark's, Venice", 'SanMarco_1', 12.339722, 45.434444, 260, 0, 56, 77, 41, 'Q172988'),
 ("Doge's Palace, Venice", 'DogesPalace_1', 12.340417, 45.433667, 170, 0, 73, 89, 27, 'Q189883'),
 ('Campanile, Venice', 'CampanileVenice_1', 12.339028, 45.434028, 170, 0, 14, 14, 99, 'Q754194'),
 ('Santa Maria della Salute, Venice', 'Salute_1', 12.33473, 45.43057, 20, 0, 44, 72, 58, 'Q52531'),
 ('Florence Cathedral', 'DuomoFlorence_1', 11.2566, 43.77315, 285, 0, 86, 255, 114, 'Q191739'),
 ('Palazzo Vecchio, Florence', 'PalazzoVecchio_1', 11.256111, 43.769444, 285, 0, 36, 120, 94, 'Q271928'),
 ('Santa Croce, Florence', 'SantaCroce_1', 11.26274, 43.76845, 280, 0, 74, 118, 78, 'Q51177'),
 ('Cathedral and tower, Pisa', 'PisaDuomo_1', 10.3954, 43.7232, 280, 0, 70, 272, 56, 'Q39054'),
 ('Castel Nuovo, Naples', 'CastelNuovo_1', 14.253807, 40.838376, 270, 0, 78, 78, 42, 'Q781219'),
 ("Castel Sant'Elmo, Naples", 'CastelSantElmo_1', 14.239329, 40.84362, 90, 0, 139, 132, 21, 'Q1048627'),
 ('Royal Palace, Naples', 'PalaceNaples_1', 14.249283, 40.836136, 285, 0, 171, 112, 28, 'Q426339'),
 ('Monte Cassino', 'MonteCassino_1', 13.813889, 41.49, 215, 0, 201, 69, 46, 'Q154372'),
 ('Tower of Belém, Lisbon', 'BelemTower_1', -9.215833, 38.691389, 180, 0, 21, 43, 34, 'Q215003'),
 ('Monastery of the Hieronymites, Lisbon', 'Jeronimos_1', -9.205601, 38.697846, 180, 0, 301, 136, 54, 'Q272781'),
 ('Praça do Comércio, Lisbon', 'PracaDoComercio_1', -9.136389, 38.70775, 180, 0, 222, 194, 40, 'Q999002; 28 m inland of it, for the bank of the map'),
 ('Castle of St George, Lisbon', 'SaoJorge_1', -9.13333, 38.71389, 200, 0, 102, 86, 20, 'Q636780'),
 ('Alexander Nevsky Cathedral, Sofia', 'NevskySofia_1', 23.332969, 42.695839, 265, 0, 50, 74, 53, 'Q43282'),
 ('National Assembly, Belgrade', 'AssemblyBelgrade_1', 20.4659, 44.8117, 225, 0, 102, 69, 50, 'none: general knowledge'),
 ('Kalemegdan, Belgrade', 'Kalemegdan_1', 20.4503, 44.8236, 160, 0, 280, 172, 24, 'Q1409017'),
 ('Athenaeum, Bucharest', 'AthenaeumBucharest_1', 26.0973, 44.4413, 210, 0, 47, 71, 41, 'Q755457'),
 ('Royal Palace, Bucharest', 'PalaceBucharest_1', 26.09587, 44.43933, 85, 0, 110, 82, 26, 'Q3361220'),
 ('Zagreb Cathedral', 'CathedralZagreb_1', 15.979722, 45.814444, 265, 0, 49, 80, 105, 'Q312220'),
 ('St Sophia, Kiev', 'SophiaKiev_1', 30.514444, 50.452778, 265, 0, 120, 201, 80, 'Q830054'),
 ('Monastery of the Caves, Kiev', 'LavraKiev_1', 30.5570, 50.4346, 270, 0, 169, 129, 103, 'Q242711'),
 ("St Andrew's, Kiev", 'StAndrewKiev_1', 30.5179, 50.4490, 270, 0, 28, 40, 40, 'none: general knowledge'),
 ("St Volodymyr's, Kiev", 'StVolodymyrKiev_1', 30.508717, 50.444942, 240, 0, 30, 54, 49, 'Q1417441'),
 ('Derzhprom, Kharkov', 'Derzhprom_1', 36.227083, 50.006667, 130, 0, 150, 120, 63, 'Q1975624; plain mass'),
 ('Assumption Cathedral, Smolensk', 'CathedralSmolensk_1', 32.0567, 54.7886, 265, 0, 42, 52, 74, 'none: general knowledge'),
 ('Opera, Odessa', 'OperaOdessa_1', 30.7413, 46.4855, 200, 0, 62, 90, 40, 'Q195513'),
 ('Mont-Saint-Michel', 'MontSaintMichel_1', -1.511385, 48.636051, 180, 0, 267, 244, 150, 'Q651388'),
 ('Edinburgh Castle', 'EdinburghCastle_1', -3.20073, 55.9487, 180, 0, 279, 130, 36, 'Q212065'),
 ('York Minster', 'YorkMinster_1', -1.081944, 53.961944, 250, 0, 72, 160, 74, 'Q252575'),
 ('Canterbury Cathedral', 'CanterburyCathedral_1', 1.083001, 51.279811, 265, 0, 50, 160, 78, 'Q29265'),
 ('Lincoln Cathedral', 'LincolnCathedral_1', -0.536111, 53.234444, 270, 0, 70, 149, 83, 'Q390169'),
 ('Coventry Cathedral', 'CoventryCathedral_1', -1.507222, 52.408333, 255, 0, 37, 99, 90, 'Q1138070'),
 ('Liverpool Cathedral', 'LiverpoolCathedral_1', -2.97305, 53.39751, 15, 0, 60, 124, 56, 'Q1866506; as far as it was built'),
 ('Royal Liver Building, Liverpool', 'LiverBuilding_1', -2.9958, 53.4058, 250, 0, 94, 56, 96, 'Q1469988'),
 ('Dover Castle', 'DoverCastle_1', 1.323503, 51.128268, 0, 0, 241, 241, 33, 'Q950970'),
]
EUROPE_BRIDGES = []
EUROPE_GROUNDS = []
CITIES = [PARIS, LONDON, BERLIN, MOSCOW, ROME, VIENNA, PRAGUE, BUDAPEST, ATHENS, ISTANBUL, CAIRO, EAST, WARSAW, LENINGRAD, COLOGNE, MADRID, BARCELONA, EUROPE]
BRIDGES = [PARIS_BRIDGES, LONDON_BRIDGES, BERLIN_BRIDGES, MOSCOW_BRIDGES, ROME_BRIDGES, VIENNA_BRIDGES, PRAGUE_BRIDGES, BUDAPEST_BRIDGES, ATHENS_BRIDGES, ISTANBUL_BRIDGES, CAIRO_BRIDGES, EAST_BRIDGES, WARSAW_BRIDGES, LENINGRAD_BRIDGES, COLOGNE_BRIDGES, MADRID_BRIDGES, BARCELONA_BRIDGES, EUROPE_BRIDGES]
GROUNDS = [PARIS_GROUNDS, LONDON_GROUNDS, BERLIN_GROUNDS, MOSCOW_GROUNDS, ROME_GROUNDS, VIENNA_GROUNDS, PRAGUE_GROUNDS, BUDAPEST_GROUNDS, ATHENS_GROUNDS, ISTANBUL_GROUNDS, CAIRO_GROUNDS, EAST_GROUNDS, WARSAW_GROUNDS, LENINGRAD_GROUNDS, COLOGNE_GROUNDS, MADRID_GROUNDS, BARCELONA_GROUNDS, EUROPE_GROUNDS]
def days(a, b):                                                         # first day it stands there and first day it does not, '' for always; counted from 1 January 1936
    import datetime; f = lambda t, e: (datetime.date.fromisoformat(t) - datetime.date(1936, 1, 1)).days if t else e; return f(a, -1000000), f(b, 1000000)
def rows():
    out = []
    for city, bridges, grounds in zip(CITIES, BRIDGES, GROUNDS):            # city by city: a new one comes behind all that stood there
        for n, m, lon, lat, way, clear, L, D, H, src, *when in city:
            t = float(way[:-1]) if isinstance(way, str) else 180 - way + north(lon, lat); out.append(('building', n, 'Landmark_' + m, f'{lon:.6f}', f'{lat:.6f}', f'{t % 360:.1f}', clear, L, D, H, '%d..%d' % days(*when) if when else '', W + src + MAP))
        out += [('bridge', n, 'Landmark_' + m, f'{lon:.6f}', f'{lat:.6f}', '', '', L, *(D or ['']), '', k, 'the crossing on the map; arches: Wikipedia' + src) for n, m, lon, lat, L, k, src, *D in bridges]     # a last number: its width, and that it carries rails
        out += [('ground', n, what, f'{lon:.6f}', f'{lat:.6f}', f'{t % 360:.1f}', clear, L, D, '', '', 'read off the streets of the map') for n, what, lon, lat, t, clear, L, D in grounds]
    return out
