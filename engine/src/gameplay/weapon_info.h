/* r88: every weapon Niko can carry, with the numbers of the game (common/data/WeaponInfo.xml): damage of a bullet, magazine, seconds between shots, seconds to reload, reach in metres.
   price and ammo: gunlockup.sco (0: the shops do not sell it). mesh: place in ARMAS.DAT (weapons.py). game: number of the weapon in the scripts. clip: letter of its movements in ANIM.DAT.
   support: where the left hand holds a long gun, from the right one (gun_grip2 - gun_grip of the model). The first ten keep their places: saved games hold a bit for each */
#ifndef WEAPON_INFO_H
#define WEAPON_INFO_H
enum { W_NONE, W_PISTOL, W_UZI, W_SHOTGUN, W_AK47, W_GRENADE, W_ROCKET, W_MP5, W_M4, W_BAT, W_DEAGLE, W_BARETTA, W_PSG1, W_M40, W_KNIFE, W_MOLOTOV, W_CUE, NWEAPON };
typedef struct { const char *name; char clip; unsigned char mesh, game, damage, mag, pellets, two, slot; float every, reload, reach, kick; const char *shot, *load; int price, ammo; float support[3]; } WeaponInfo;
extern const WeaponInfo weapon_[NWEAPON];
#define WEAPON(a) (&weapon_[(a) > 0 && (a) < NWEAPON ? (a) : 0])
#define IS_CLUB(a) ((a) == W_BAT || (a) == W_CUE)
#define IS_MELEE(a) (IS_CLUB(a) || (a) == W_KNIFE)
#define IS_THROWN(a) ((a) == W_GRENADE || (a) == W_MOLOTOV)
#define IS_SNIPER(a) ((a) == W_PSG1 || (a) == W_M40)
#define ALL_WEAPONS ((1 << NWEAPON) - 2)
int weaponOfGame(int g); /* number of the scripts -> ours, 0 if it has none */
int weaponMesh(int g); /* number of the scripts -> model in the hand, -1 none */
extern int scoped; /* looking through the rifle scope */
#endif
