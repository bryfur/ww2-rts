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
 ('Trinità dei Monti and the Spanish Steps', 'TrinitaDeiMonti_1', *R_(136, 1135), 245, 0, 44, 136, 40, 'Q1229008'),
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
 ('Capitol, slope', 'grove', *R_(-40, -300), 30, 0, 110, 60), ('Vatican gardens', 'grove', *R_(-2610, 1090), -5, 0, 260, 420), ('Piazza dei Cinquecento', 'square', *R_(1540, 655), 44, 0, 180, 110),
]
CITIES = [PARIS, LONDON, BERLIN]
BRIDGES = [PARIS_BRIDGES, LONDON_BRIDGES, BERLIN_BRIDGES]
GROUNDS = [PARIS_GROUNDS, LONDON_GROUNDS, BERLIN_GROUNDS]
def days(a, b):                                                         # first day it stands there and first day it does not, '' for always; counted from 1 January 1936
    import datetime; f = lambda t, e: (datetime.date.fromisoformat(t) - datetime.date(1936, 1, 1)).days if t else e; return f(a, -1000000), f(b, 1000000)
def rows():
    out = []
    for city, bridges, grounds in zip(CITIES, BRIDGES, GROUNDS):            # city by city: a new one comes behind all that stood there
        for n, m, lon, lat, way, clear, L, D, H, src, *when in city:
            t = float(way[:-1]) if isinstance(way, str) else 180 - way + north(lon, lat); out.append(('building', n, 'Landmark_' + m, f'{lon:.6f}', f'{lat:.6f}', f'{t % 360:.1f}', clear, L, D, H, '%d..%d' % days(*when) if when else '', W + src + MAP))
        out += [('bridge', n, 'Landmark_' + m, f'{lon:.6f}', f'{lat:.6f}', '', '', L, '', '', k, 'the crossing on the map; arches: Wikipedia' + src) for n, m, lon, lat, L, k, src in bridges]
        out += [('ground', n, what, f'{lon:.6f}', f'{lat:.6f}', f'{t % 360:.1f}', clear, L, D, '', '', 'read off the streets of the map') for n, what, lon, lat, t, clear, L, D in grounds]
    return out
