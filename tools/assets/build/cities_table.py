# The landmarks of the great cities for data/map/landmarks.tsv: landmarks_table.py writes them behind its own. New cities go to the end, never between.
# Each: name, model, lon, lat, the way its front looks (compass degrees; a number with 'm' is measured on the map itself, counter-clockwise from its east to the model's x axis), clear, length, depth, height, source.
# W Q...: the position is Wikidata's (CC0), sometimes moved by some metres so that the building stands between the streets round it as the map has them (plan.py draws both). Sizes: at the head of paris.py and its like.
import math
from plan import north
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
 ('Palais de Chaillot', 'Chaillot_1', 2.288070, 48.862340, 134.5, 0, 392, 123, 27, 'Q13360213; built 1935 to 1937; a plain mass, because its architects are not dead for seventy years'),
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
 ('Champ de Mars', 'lawn', 2.298287, 48.855868, -57.9, 45, 960, 230),
 ('Gardens of the Trocadéro', 'lawn', 2.289889, 48.861222, -57.9, 60, 230, 280),
 ('Esplanade des Invalides', 'lawn', 2.313192, 48.860844, 74, 50, 430, 230),
 ('Gardens of the Invalides', 'lawn', 2.312826, 48.856079, 74, 14, 440, 270),
 ('Tuileries, flower beds', 'lawn', 2.329738, 48.862788, -39, 16, 215, 290),
 ('Tuileries, groves', 'grove', 2.325729, 48.864031, -39, 20, 430, 290),
 ('Place du Carrousel', 'lawn', 2.332270, 48.862087, -36, 0, 300, 200),
 ('Cour Napoléon', 'square', 2.335067, 48.861331, -36, 0, 300, 125),
 ('Place de la Concorde', 'square', 2.321133, 48.865475, -39, 0, 212, 340),
 ('Place Vendôme', 'square', 2.329444, 48.867500, 45, 0, 140, 124),
 ('Parvis Notre-Dame', 'square', 2.348556, 48.853394, -40, 0, 100, 95),
 ('Garden of Notre-Dame', 'lawn', 2.350501, 48.852662, -40, 15, 230, 120),
 ("Place de l'Hôtel de Ville", 'square', 2.350875, 48.856380, 50, 0, 130, 75),
 ('Place Saint-Sulpice', 'square', 2.333418, 48.850829, -14, 0, 85, 60),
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
CITIES = [PARIS]
BRIDGES = [PARIS_BRIDGES]
GROUNDS = [PARIS_GROUNDS]
def rows():
    out = []
    for city in CITIES:
        for n, m, lon, lat, way, clear, L, D, H, src in city:
            t = float(way[:-1]) if isinstance(way, str) else 180 - way + north(lon, lat); out.append(('building', n, 'Landmark_' + m, f'{lon:.6f}', f'{lat:.6f}', f'{t % 360:.1f}', clear, L, D, H, '', W + src + MAP))
    for city in BRIDGES: out += [('bridge', n, 'Landmark_' + m, f'{lon:.6f}', f'{lat:.6f}', '', '', L, '', '', k, 'the crossing on the map; arches: Wikipedia' + src) for n, m, lon, lat, L, k, src in city]
    for city in GROUNDS: out += [('ground', n, what, f'{lon:.6f}', f'{lat:.6f}', f'{t % 360:.1f}', clear, L, D, '', '', 'read off the streets of the map') for n, what, lon, lat, t, clear, L, D in city]
    return out
