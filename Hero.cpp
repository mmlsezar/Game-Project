#include "Hero.h"
#include "Game.h"
#include <iostream>
#include <cmath>
using namespace std;

Hero::Hero(string n, string r, int hpValue, int ultNeed) {
    name = n;
    role = r;
    maxHp = hpValue;
    hp = hpValue;
    ultimateNeed = ultNeed;
    rageCounter = 0;
}

string Hero::getName() const { return name; }
string Hero::getRole() const { return role; }
int Hero::getHp() const { return hp; }
int Hero::getMaxHp() const { return maxHp; }
int Hero::getRage() const { return rageCounter; }
int Hero::getUltimateNeed() const { return ultimateNeed; }
bool Hero::isAlive() const { return hp > 0; }
bool Hero::ultimateReady() const { return isAlive() && !disabled && rageCounter >= ultimateNeed; }

void Hero::setHp(int newHp) {
    if (newHp < 0) newHp = 0;
    if (newHp > maxHp) newHp = maxHp;
    hp = newHp;
}

void Hero::healRaw(int amount) {
    if (!isAlive()) return;
    setHp(hp + amount);
}

void Hero::damageRaw(int amount) {
    if (!isAlive()) return;
    setHp(hp - amount);
}

void Hero::addRage() {
    if (isAlive() && !disabled && rageCounter < ultimateNeed) rageCounter++;
}

void Hero::resetRage() { rageCounter = 0; }

void Hero::clearEffects() {
    shield = 0;
    shieldTurns = 0;
    hidden = false;
    hiddenTurns = 0;
    damageBoostTurns = 0;
    damageBoostPercent = 0.0;
    regenTurns = 0;
    regenAmount = 0;
    scorpions = 0;
    markTurns = 0;
    markedDamage = 0;
    disabled = false;
    pouyaWait = 0;
}

void Hero::reviveWithHp(int amount) {
    hp = amount;
    if (hp > maxHp) hp = maxHp;
    clearEffects();
}

// ---------------- Doctor White ----------------
DoctorWhite::DoctorWhite() : Hero("Doctor White", "Healer", 550, 4) {}
string DoctorWhite::skill1Name() const { return "Aspirin"; }
string DoctorWhite::skill2Name() const { return "Doping"; }
string DoctorWhite::ultimateName() const { return "Operation Room"; }
string DoctorWhite::ultimateSentence() const { return "Bring him to the table... he survives if he is lucky."; }
int DoctorWhite::skill1Cost() const { return 3; }
int DoctorWhite::skill2Cost() const { return 4; }
int DoctorWhite::ultimateCost() const { return 4; }

bool DoctorWhite::skill1(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    int ally = game.randomAliveIndex(myTeam, true);
    if (ally != -1) game.healHero(myTeam, ally, 40);

    int damage = game.boostedDamage(myTeam, myIndex, 40);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    return true;
}

bool DoctorWhite::skill2(Game& game, int myTeam, int myIndex) {
    int ally = game.chooseAllyTarget(myTeam, true);
    if (ally == -1) return false;

    game.teams[myTeam].heroes[ally]->damageBoostTurns = 2;
    game.teams[myTeam].heroes[ally]->damageBoostPercent = 0.20;
    cout << game.teams[myTeam].heroes[ally]->getName() << " got 20% damage boost for 2 turns.\n";
    return true;
}

bool DoctorWhite::ultimate(Game& game, int myTeam, int myIndex) {
    int target = game.chooseDeadAlly(myTeam, myIndex);
    if (target == -1) {
        cout << "No dead teammate to revive.\n";
        return false;
    }
    cout << ultimateSentence() << "\n";
    game.reviveHero(myTeam, target, 200);
    return true;
}

// ---------------- Taha Small ----------------
TahaSmall::TahaSmall() : Hero("Taha Small", "Healer", 500, 3) {}
string TahaSmall::skill1Name() const { return "Sharp Razor"; }
string TahaSmall::skill2Name() const { return "Blood Serum"; }
string TahaSmall::ultimateName() const { return "Full Quarantine"; }
string TahaSmall::ultimateSentence() const { return "Everyone stay where you are! This area is infected!"; }
int TahaSmall::skill1Cost() const { return 2; }
int TahaSmall::skill2Cost() const { return 4; }
int TahaSmall::ultimateCost() const { return 4; }

bool TahaSmall::skill1(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    int lowAlly = game.lowestAliveIndex(myTeam, true);
    if (lowAlly != -1) game.healHero(myTeam, lowAlly, 20);

    int damage = game.boostedDamage(myTeam, myIndex, 30);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    return true;
}

bool TahaSmall::skill2(Game& game, int myTeam, int myIndex) {
    int ally = game.chooseAllyTarget(myTeam, true);
    if (ally == -1) return false;

    game.teams[myTeam].heroes[ally]->regenTurns = 2;
    game.teams[myTeam].heroes[ally]->regenAmount = 40;
    cout << game.teams[myTeam].heroes[ally]->getName() << " will heal 40 HP for 2 turns.\n";
    return true;
}

bool TahaSmall::ultimate(Game& game, int myTeam, int myIndex) {
    int lowAlly = game.lowestAliveIndex(myTeam, true);
    if (lowAlly == -1) return false;
    cout << ultimateSentence() << "\n";
    game.healHero(myTeam, lowAlly, 200);
    return true;
}

// ---------------- Dany Golang ----------------
DanyGolang::DanyGolang() : Hero("Dany Golang", "Defender", 600, 4) {
    lastLockedTarget = -1;
}
string DanyGolang::skill1Name() const { return "Locked"; }
string DanyGolang::skill2Name() const { return "Elephant Killer"; }
string DanyGolang::ultimateName() const { return "Family Bunker"; }
string DanyGolang::ultimateSentence() const { return "Nobody passes this line!"; }
int DanyGolang::skill1Cost() const { return 2; }
int DanyGolang::skill2Cost() const { return 4; }
int DanyGolang::ultimateCost() const { return 4; }

bool DanyGolang::skill1(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    int baseDamage = 20;
    if (target == lastLockedTarget) baseDamage = (int)round(baseDamage * 1.6);
    lastLockedTarget = target;

    int damage = game.boostedDamage(myTeam, myIndex, baseDamage);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    return true;
}

bool DanyGolang::skill2(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    int high = game.highestAliveIndex(enemyTeam, false);
    int damage = game.boostedDamage(myTeam, myIndex, 50);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    if (high != -1 && high != target) {
        game.damageHero(myTeam, myIndex, enemyTeam, high, damage, false);
    }
    return true;
}

bool DanyGolang::ultimate(Game& game, int myTeam, int myIndex) {
    int lowAlly = game.lowestAliveIndex(myTeam, true);
    if (lowAlly == -1) return false;

    cout << ultimateSentence() << "\n";
    game.teams[myTeam].heroes[lowAlly]->shield = 250;
    game.teams[myTeam].heroes[lowAlly]->shieldTurns = 2;
    cout << game.teams[myTeam].heroes[lowAlly]->getName() << " got a 250 shield for 2 turns.\n";
    return true;
}

// ---------------- Amin Imeni ----------------
AminImeni::AminImeni() : Hero("Amin Imeni", "Attacker", 500, 3) {}
string AminImeni::skill1Name() const { return "Last Bullet"; }
string AminImeni::skill2Name() const { return "Friendly Hit"; }
string AminImeni::ultimateName() const { return "Unsafe Scream"; }
string AminImeni::ultimateSentence() const { return "One... two... three... BOOM... who remained? Not important."; }
int AminImeni::skill1Cost() const { return 3; }
int AminImeni::skill2Cost() const { return 3; }
int AminImeni::ultimateCost() const { return 4; }

bool AminImeni::skill1(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    int baseDamage = 55;
    int firstDamage = game.boostedDamage(myTeam, myIndex, baseDamage);
    if (game.teams[enemyTeam].heroes[target]->getHp() <= firstDamage) {
        baseDamage = 110;
    }
    int damage = game.boostedDamage(myTeam, myIndex, baseDamage);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    return true;
}

bool AminImeni::skill2(Game& game, int myTeam, int myIndex) {
    int ally = game.chooseAllyTarget(myTeam, true, myIndex);
    if (ally == -1) {
        cout << "No teammate available.\n";
        return false;
    }

    game.damageHero(myTeam, myIndex, myTeam, ally, 25, true);
    game.healHero(myTeam, myIndex, 75);
    return true;
}

bool AminImeni::ultimate(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.randomAliveIndex(enemyTeam, false);
    if (target == -1) return false;

    cout << ultimateSentence() << "\n";
    int damage = game.boostedDamage(myTeam, myIndex, 250);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);

    for (int i = 0; i < (int)game.teams[myTeam].heroes.size(); i++) {
        if (i != myIndex && game.teams[myTeam].heroes[i]->isAlive()) {
            game.damageHero(myTeam, myIndex, myTeam, i, 30, true);
        }
    }
    return true;
}

// ---------------- Taha Big ----------------
TahaBig::TahaBig() : Hero("Taha Big", "Attacker", 500, 4) {}
string TahaBig::skill1Name() const { return "Barrage"; }
string TahaBig::skill2Name() const { return "X-Ray"; }
string TahaBig::ultimateName() const { return "Brother Revenge"; }
string TahaBig::ultimateSentence() const { return "This one was for my little brother... now it is your turn."; }
int TahaBig::skill1Cost() const { return 3; }
int TahaBig::skill2Cost() const { return 4; }
int TahaBig::ultimateCost() const { return 3; }

bool TahaBig::skill1(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    bool did = false;
    int damage = game.boostedDamage(myTeam, myIndex, 30);
    for (int i = 0; i < (int)game.teams[enemyTeam].heroes.size(); i++) {
        if (game.teams[enemyTeam].heroes[i]->isAlive()) {
            game.damageHero(myTeam, myIndex, enemyTeam, i, damage, true);
            did = true;
        }
    }
    return did;
}

bool TahaBig::skill2(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    int damage = game.boostedDamage(myTeam, myIndex, 90);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    game.teams[myTeam].heroes[myIndex]->hidden = true;
    game.teams[myTeam].heroes[myIndex]->hiddenTurns = 2; // so it stays hidden during enemy turn
    cout << getName() << " is hidden for one turn.\n";
    return true;
}

bool TahaBig::ultimate(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.randomAliveIndex(enemyTeam, false);
    if (target == -1) return false;

    cout << ultimateSentence() << "\n";
    game.markHero(enemyTeam, target, 360);
    return true;
}

// ---------------- Pouya Kazhdom ----------------
PouyaKazhdom::PouyaKazhdom() : Hero("Pouya Kazhdom", "Attacker", 550, 3) {}
string PouyaKazhdom::skill1Name() const { return "Dagger"; }
string PouyaKazhdom::skill2Name() const { return "Scorpion"; }
string PouyaKazhdom::ultimateName() const { return "Scorpion Tail"; }
string PouyaKazhdom::ultimateSentence() const { return "Did you see my sting? No? Good... you will never see it again."; }
int PouyaKazhdom::skill1Cost() const { return 2; }
int PouyaKazhdom::skill2Cost() const { return 4; }
int PouyaKazhdom::ultimateCost() const { return 5; }

bool PouyaKazhdom::skill1(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    int baseDamage = 40;
    int extra = game.teams[enemyTeam].heroes[target]->scorpions * 60;
    if (extra > 0) cout << "Scorpions are activated: extra " << extra << " damage.\n";

    int damage = game.boostedDamage(myTeam, myIndex, baseDamage + extra);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    return true;
}

bool PouyaKazhdom::skill2(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    game.teams[enemyTeam].heroes[target]->scorpions++;
    cout << "A scorpion is locked on " << game.teams[enemyTeam].heroes[target]->getName()
         << ". Total scorpions: " << game.teams[enemyTeam].heroes[target]->scorpions << "\n";
    return true;
}

bool PouyaKazhdom::ultimate(Game& game, int myTeam, int myIndex) {
    cout << ultimateSentence() << "\n";
    hidden = true;
    disabled = true;
    hiddenTurns = 0;
    pouyaWait = 3;
    cout << getName() << " disappeared. He will attack randomly after 3 turns.\n";
    return true;
}

// ---------------- Agha Shahryar ----------------
AghaShahryar::AghaShahryar() : Hero("Agha Shahryar", "Joker", 500, 4) {}
string AghaShahryar::skill1Name() const { return "Mockery"; }
string AghaShahryar::skill2Name() const { return "Stubborn"; }
string AghaShahryar::ultimateName() const { return "World Reverse"; }
string AghaShahryar::ultimateSentence() const { return "Good becomes bad... bad becomes good... who am I? AGHA SHAHRYAR!"; }
int AghaShahryar::skill1Cost() const { return 2; }
int AghaShahryar::skill2Cost() const { return 4; }
int AghaShahryar::ultimateCost() const { return 8; }

bool AghaShahryar::skill1(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    int target = game.chooseEnemyTarget(enemyTeam, false);
    if (target == -1) return false;

    if (game.chance(20)) {
        cout << "Shot missed!\n";
        return true;
    }

    int damage = game.boostedDamage(myTeam, myIndex, 60);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    return true;
}

bool AghaShahryar::skill2(Game& game, int myTeam, int myIndex) {
    int enemyTeam = game.enemyOf(myTeam);
    cout << "Choose one enemy as the main target. Damage goes to another random enemy.\n";
    int notThis = game.chooseEnemyTarget(enemyTeam, false);
    if (notThis == -1) return false;

    int target = game.randomAliveIndex(enemyTeam, false, notThis);
    if (target == -1) target = notThis;

    int damage = game.boostedDamage(myTeam, myIndex, 100);
    game.damageHero(myTeam, myIndex, enemyTeam, target, damage, false);
    return true;
}

bool AghaShahryar::ultimate(Game& game, int myTeam, int myIndex) {
    cout << ultimateSentence() << "\n";
    game.reverseRounds = 2;
    cout << "World reverse is active for 2 rounds. Damage becomes heal and heal becomes damage.\n";
    return true;
}

// ---------------- Factory ----------------
int heroCountInFile() { return 7; }

shared_ptr<Hero> createHeroById(int id) {
    switch (id) {
        case 1: return make_shared<DoctorWhite>();
        case 2: return make_shared<TahaSmall>();
        case 3: return make_shared<DanyGolang>();
        case 4: return make_shared<AminImeni>();
        case 5: return make_shared<TahaBig>();
        case 6: return make_shared<PouyaKazhdom>();
        case 7: return make_shared<AghaShahryar>();
        default: return nullptr;
    }
}

void printHeroList() {
    cout << "\nAvailable heroes from the PDF:\n";
    cout << "1) Doctor White    HP 550  Healer\n";
    cout << "2) Taha Small      HP 500  Healer\n";
    cout << "3) Dany Golang     HP 600  Defender\n";
    cout << "4) Amin Imeni      HP 500  Attacker\n";
    cout << "5) Taha Big        HP 500  Attacker\n";
    cout << "6) Pouya Kazhdom   HP 550  Attacker (bonus)\n";
    cout << "7) Agha Shahryar   HP 500  Joker (bonus)\n";
}
