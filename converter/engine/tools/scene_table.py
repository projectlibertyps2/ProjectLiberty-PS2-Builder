"""Original cutscenes the missions ask for (r88), one line each: the converter (cutscenes.py), the rooms (interiors.py), the build (build.py) and the engine (scene_table.h) all read this table.
Scenes 1 to 11 are the older ones, described in cutscenes.py. Run this file to write engine/src/gameplay/scene_table.h."""
import os
# interiors of the map used as a stage: position and turn (z, w) exactly as the map file gives them
MLO = {'michelle': ((934.731, -189.653, 34.138), (0, -1)), 'limo': ((810.7222, -272.6082, 14.3378), (-1, 0)), 'vladsbar': ((930.3748, -494.2084, 14.4846), (.7071068, -.7071068)), 'jacobmilo01': ((1329.502, 130.859, 38.112), (0, -1)),
       'yout_club': ((390.6143, 1481.1149, 11.328), (-.4617, -.887)), 'ss_sexsmilo01': ((790.1764, -535.464, 7.65), (.4226, -.9063)), 'ss_ware3milo01': ((713.6287, 1459.1691, 13.8498), (0, -1)), 'bronxsavehouse': ((600.5905, 1411.0876, 16.4713), (0, -1)),
       'brucie': ((874.0648, -113.5634, 5.0001), (0, -1)), 'studio_apt2': ((799.8693, 138.3728, 27.8025), (-.9659, -.2588)), 'projectrm3': ((359.4618, 1526.6023, 20.4181), (.8434, -.5373)), 'drugden': ((1367.4287, 205.2437, 26.6789), (0, -1)),
       'copshop': ((-408.2737, 287.0092, 17.7764), (0, -1)), 'playboyintmilo01': ((-425.7589, 1473.5157, 0.), (0, -1)), 'playboyx': ((-417.9431, 1457.4547, 37.9664), (-1, 0)), 'bronxsavstairs': ((599.3931, 1403.1864, 10.6045), (0, -1)),
       'harlrm1': ((-130.8424, 1496.3933, 21.7792), (-.9239, -.3827)), 'newmansionmilo01': ((1315.5872, -848.5546, 14.9737), (.7071068, -.7071068)), 'cabaret': ((957.678, -274.427, 17.124), (-1, 0))}
# number: (scene, room of the engine or -1 in the city, interior or place of the map)
MORE = {12: ('mich_a', 38, 'michelle'), 13: ('rom3_a', 36, 'limo'), 14: ('rom6_a', 39, 'limo'), 15: ('rom8_a', 39, 'limo'), 16: ('r_9', 39, 'limo'), 17: ('vla2_a', 37, 'vladsbar'), 18: ('vla4_a', 37, 'vladsbar'), 19: ('rom8_b', 37, 'vladsbar'),
        20: ('lilj1_a', 40, 'jacobmilo01'), 21: ('lilj2_a', 40, 'jacobmilo01'), 22: ('fau1_a', -1, (987.49, -290.98, 20.42)), 23: ('fau1_b', 33, 'newmansionmilo01'), 24: ('fau2_a', 33, 'newmansionmilo01'), 25: ('fau4_a', 33, 'newmansionmilo01'),
        26: ('fau3_a', 41, 'cabaret'), 27: ('imfau6', 41, 'cabaret'), 28: ('fau6_a', -1, (902.12, -602.39, 12.93)), 29: ('fau7_a', -1, (732.66, -63.24, 4.82)), 30: ('imrom4', -1, (1237.57, -511.14, 13.03)),
        31: ('em_1', 42, 'yout_club'), 32: ('em_2', 42, 'yout_club'), 33: ('em_5', 42, 'yout_club'), 34: ('imfau2', 43, 'ss_sexsmilo01'), 35: ('imem1', 44, 'ss_ware3milo01'), 36: ('rp_11b', 45, 'bronxsavehouse'), 37: ('rp_11', -1, (952.67, 574.43, 21.57)), 38: ('imfau4', -1, (973., -610.88, 13.14)),
        39: ('br_1', 46, 'brucie'), 40: ('br_4', 46, 'brucie'), 41: ('br_2', 47, 'studio_apt2'), 42: ('br_3', 47, 'studio_apt2'), 43: ('em_3', 48, 'projectrm3'), 44: ('em_4', 48, 'projectrm3'), 45: ('em_6', 48, 'projectrm3'), 46: ('em_7', 48, 'projectrm3'), 47: ('em_4b', 49, 'drugden'),
        48: ('fm_1', -1, (-121.99, -1035.82, 4.15)), 49: ('fm_2', 50, 'copshop'), 50: ('fm_3', 50, 'copshop'), 51: ('fm_4', -1, (-152.84, -896.68, 2.96)), 52: ('imem6', 44, 'ss_ware3milo01'), 53: ('imem7', -1, (1253.71, 675.64, 36.30)), 54: ('px_1', 51, 'playboyintmilo01'), 55: ('px_2', 51, 'playboyintmilo01'),
        56: ('impx4', 52, 'playboyx'), 57: ('rp12', 53, 'bronxsavstairs'), 58: ('df_2', 54, 'harlrm1'), 59: ('df_3', 54, 'harlrm1'), 60: ('vla3_a', 37, 'vladsbar')}
# rooms made for scenes: (interior, scenes filmed there, metres of street around it)
ROOMS = {33: ('newmansionmilo01', [9, 23, 24, 25], 45), 36: ('limo', [7, 13], 40), 37: ('vladsbar', [8, 17, 18, 19, 60], 30), 38: ('michelle', [12], 25), 39: ('limo', [14, 15, 16], 40), 40: ('jacobmilo01', [20, 21], 25), 41: ('cabaret', [26, 27], 30), 42: ('yout_club', [31, 32, 33], 25), 43: ('ss_sexsmilo01', [34], 25), 44: ('ss_ware3milo01', [35, 52], 50), 45: ('bronxsavehouse', [36], 25),
         46: ('brucie', [39, 40], 30), 47: ('studio_apt2', [41, 42], 30), 48: ('projectrm3', [43, 44, 45, 46], 25), 49: ('drugden', [47], 25), 50: ('copshop', [49, 50], 25), 51: ('playboyintmilo01', [54, 55], 30), 52: ('playboyx', [56], 30), 53: ('bronxsavstairs', [57], 25), 54: ('harlrm1', [58, 59], 25)}
LAST = max(MORE)
# interiors the missions walk into (interiors.py ... missionNN, doors.py, mission_adapter/rooms.py): name, [(interior, place of the map)] with the first one as the origin, doors to the street or the roof (middle of the opening, map axes), triangles
MISSION = {55: ('Strip club', [('mingecity', (1174.2, 1686.2, 15.7))], [(1144.0, 1669.6, 15.6), (1197.4, 1711.1, 16.6)], 15000),
           56: ('Laundromat', [('laundry_17x6', (1021.7, -322.8, 19.2))], [(1013.2, -324.0, 19.1), (1030.1, -319.0, 19.1)], 9000),
           57: ('China shop', [('k_china_14x11', (1282.5, 405.5, 21.5))], [(1284.2, 399.5, 21.4)], 11000),
           58: ('Apartments', [('bkn_bsh_stair1', (1312.8, 59.1, 31.6))], [(1322.9, 55.4, 31.5)], 10000),
           59: ('Tenement', [('ten_strgrnd1', (560.0, 1403.6, 10.5)), *(('ten_strflr1', (562.0, 1402.9, z)) for z in (14.9, 18.6, 22.4, 26.1)), ('shootapt', (565.0, 1392.0, 29.9))], [(573.0, 1402.9, 10.4), (555.8, 1401.6, 10.4)], 16000),
           60: ('Warehouse', [('nik_warehouse_milo', (776.5, -50.8, 7.2))], [(733.2, -63.7, 4.8), (803.7, -41.3, 4.9)], 15000),
           61: ('Sex shop', [('ss_sexsmilo01', (790.2, -535.5, 7.7))], [(783.3, -540.3, 8.4)], 12000),
           62: ('Factory', [('factory', (1198.2, 1456.5, 15.7))], [(1219.2, 1441.6, 15.6), (1190.0, 1444.4, 24.9)], 15000),
           63: ('Offices', [('lobby2', (88.2, -693.0, 13.8))], [(77.3, -679.3, 13.7), (71.4, -713.7, 3.9)], 15000),
           64: ('Harlem tenement', [('harl_tenmentgrnd', (-128.9, 1382.5, 19.4)), *(('harl_tenment', (-128.9, 1382.5, z)) for z in (23.4, 27.4)), ('harl_tenmenttp', (-128.9, 1382.5, 31.8)), ('apart', (-135.4, 1379.4, 31.8))], [(-138.5, 1383.5, 19.7), (-124.2, 1383.4, 40.5)], 15000),
           65: ('Drug den', [('drugden', (1367.4, 205.2, 26.7))], [(1365.6, 207.7, 26.6), (1366.6, 192.0, 26.6)], 16000)}
def origin(n): p = MORE[n][2]; return MLO[p][0] if isinstance(p, str) else p
def turn(n):
    """turn that undoes the one of the room (the map keeps it inverted), or None in the city"""
    p = MORE[n][2]; return (-MLO[p][1][0], MLO[p][1][1]) if isinstance(p, str) else None
if __name__ == '__main__':
    open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'gameplay', 'scene_rooms.h'), 'w', newline='\n').write('/* written by tools/scene_table.py: number of rooms, and the first of the ones the missions walk into */\n#define NROOMS %d\n#define MROOM %d\n#define MROOM_NAMES %s\n' % (max(MISSION) + 1, min(MISSION), ', '.join('"%s"' % MISSION[k][0] for k in sorted(MISSION))))
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'gameplay', 'scene_table.h'), 'w', newline='\n') as f:
        f.write('/* written by tools/scene_table.py: scene, room (-1: in the city), place on the map */\n')
        for n, (name, room, _) in sorted(MORE.items()): f.write('{"%s", %d, {%.2ff, %.2ff, %.2ff}}, /* %d */\n' % (name, room, *(float(x) for x in origin(n)), n))
