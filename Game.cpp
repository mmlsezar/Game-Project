#include "Game.h"
#include <iomanip>
#include <algorithm>
#include <ctime>
#include <limits>
using namespace std;

Team::Team() { name = "Player"; }
Team::Team(string n) { name = n; }

int Team::aliveCount() const {
    int cnt = 0;
    for (auto h : heroes) {
        if (h->isAlive()) cnt++;
    }
    return cnt;
}

bool Team::allDead() const {
    return aliveCount() == 0;
}

Game::Game() {
    rng.seed((unsigned)time(nullptr));
    teams[0] = Team("Player 1");
    teams[1] = Team("Player 2");
}

int Game::readInt(int minValue, int maxValue) {
    int x;
    while (true) {
        cin >> x;
        if (!cin.fail() && x >= minValue && x <= maxValue) return x;
        cout << "Invalid input. Enter a number between " << minValue << " and " << maxValue << ": ";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

int Game::randomNumber(int minValue, int maxValue) {
    uniform_int_distribution<int> dist(minValue, maxValue);
    return dist(rng);
}

bool Game::chance(int percent) {
    return randomNumber(1, 100) <= percent;
}

int Game::enemyOf(int teamIndex) const {
    return 1 - teamIndex;
}

int Game::energyForRound(int teamIndex, int roundNumber) {
    // Player 1: 5, 8, 9, then 10
    if (teamIndex == 0) {
        if (roundNumber == 1) return 5;
        if (roundNumber == 2) return 8;
        if (roundNumber == 3) return 9;
        return 10;
    }

    // Player 2: 8, 9, then 10
    if (roundNumber == 1) return 8;
    if (roundNumber == 2) return 9;
    return 10;
}

void Game::run() {
    cout << "=============================================\n";
    cout << "       Seyed Khandeh - Console Battle Game    \n";
    cout << "=============================================\n";
    cout << "Each player chooses 3 heroes. Max game length is 15 rounds.\n";
    cout << "Note: The uploaded PDF pages list 7 heroes, so these 7 are implemented.\n";

    chooseHeroesForTeam(0);
    chooseHeroesForTeam(1);

    int starter = randomNumber(0, 1);
    cout << "\nRandom starter: " << teams[starter].name << "\n";

    for (roundNo = 1; roundNo <= 15 && !finished; roundNo++) {
        cout << "\n\n================ ROUND " << roundNo << " ================\n";

        teams[0].energy = energyForRound(0, roundNo);
        teams[1].energy = energyForRound(1, roundNo);

        int first = starter;
        int second = enemyOf(starter);

        cout << teams[0].name << " energy: " << teams[0].energy
             << " | " << teams[1].name << " energy: " << teams[1].energy << "\n";

        applyStartEffects(first);
        checkWinnerNow();
        if (!finished) playerTurn(first);
        checkWinnerNow();

        if (!finished) {
            applyStartEffects(second);
            checkWinnerNow();
        }
        if (!finished) playerTurn(second);
        checkWinnerNow();

        if (!finished) {
            addRageForAll();
            if (reverseRounds > 0) {
                reverseRounds--;
                if (reverseRounds == 0) cout << "World reverse effect ended.\n";
            }
        }
    }

    if (!finished) {
        int alive1 = teams[0].aliveCount();
        int alive2 = teams[1].aliveCount();
        if (alive1 > alive2) winner = 1;
        else if (alive2 > alive1) winner = 2;
        else winner = 0;
        finished = true;
    }

    printFinalResult();
}

void Game::chooseHeroesForTeam(int teamIndex) {
    cout << "\n" << teams[teamIndex].name << ", choose 3 heroes.\n";
    printHeroList();

    vector<int> used(heroCountInFile() + 1, 0);
    while ((int)teams[teamIndex].heroes.size() < 3) {
        cout << "Choose hero " << teams[teamIndex].heroes.size() + 1 << " by number: ";
        int id = readInt(1, heroCountInFile());
        if (used[id]) {
            cout << "You already selected this hero. Choose another one.\n";
            continue;
        }
        shared_ptr<Hero> h = createHeroById(id);
        if (h != nullptr) {
            teams[teamIndex].heroes.push_back(h);
            used[id] = 1;
            cout << h->getName() << " selected.\n";
        }
    }
}

void Game::showStatus() const {
    cout << "\n---------------- Current Status ----------------\n";
    if (reverseRounds > 0) cout << "WORLD REVERSE ACTIVE: " << reverseRounds << " round(s) left\n";

    for (int t = 0; t < 2; t++) {
        cout << teams[t].name << " | Energy: " << teams[t].energy << " | Alive: " << teams[t].aliveCount() << "\n";
        for (int i = 0; i < (int)teams[t].heroes.size(); i++) {
            auto h = teams[t].heroes[i];
            cout << "  " << (i + 1) << ") " << left << setw(15) << h->getName()
                 << " HP: " << setw(4) << h->getHp() << "/" << setw(4) << h->getMaxHp()
                 << " Rage: " << h->getRage() << "/" << h->getUltimateNeed();

            if (!h->isAlive()) cout << " [DEAD]";
            if (h->shield > 0) cout << " [Shield " << h->shield << "]";
            if (h->hidden) cout << " [Hidden]";
            if (h->disabled) cout << " [Disabled " << h->pouyaWait << "]";
            if (h->damageBoostTurns > 0) cout << " [Boost]";
            if (h->regenTurns > 0) cout << " [Regen]";
            if (h->scorpions > 0) cout << " [Scorpions " << h->scorpions << "]";
            if (h->markTurns > 0) cout << " [Marked]";
            if (h->ultimateReady()) cout << " [ULT READY]";
            cout << "\n";
        }
        cout << "\n";
    }
}

void Game::playerTurn(int teamIndex) {
    cout << "\n>>> " << teams[teamIndex].name << " turn started.\n";

    while (!finished && teams[teamIndex].energy > 0) {
        showStatus();
        cout << teams[teamIndex].name << " energy = " << teams[teamIndex].energy << "\n";
        cout << "1) Use ability\n";
        cout << "2) End turn\n";
        cout << "Choose: ";
        int menu = readInt(1, 2);

        if (menu == 2) {
            cout << teams[teamIndex].name << " ended the turn.\n";
            break;
        }

        int heroIndex = chooseActionHero(teamIndex);
        if (heroIndex == -1) {
            cout << "No usable hero.\n";
            break;
        }

        auto hero = teams[teamIndex].heroes[heroIndex];
        cout << "\nChoose ability for " << hero->getName() << ":\n";
        cout << "1) " << hero->skill1Name() << "   Cost: " << hero->skill1Cost() << "\n";
        cout << "2) " << hero->skill2Name() << "   Cost: " << hero->skill2Cost() << "\n";
        cout << "3) " << hero->ultimateName() << "   Cost: " << hero->ultimateCost();
        if (hero->ultimateReady()) cout << "  [READY]\n";
        else cout << "  [NOT READY]\n";
        cout << "4) Back\n";
        cout << "Choose: ";
        int ability = readInt(1, 4);
        if (ability == 4) continue;

        int cost = 0;
        bool used = false;

        if (ability == 1) cost = hero->skill1Cost();
        if (ability == 2) cost = hero->skill2Cost();
        if (ability == 3) cost = hero->ultimateCost();

        if (teams[teamIndex].energy < cost) {
            cout << "Not enough energy.\n";
            continue;
        }

        if (ability == 3 && !hero->ultimateReady()) {
            cout << "Ultimate is not ready yet.\n";
            continue;
        }

        if (ability == 1) used = hero->skill1(*this, teamIndex, heroIndex);
        else if (ability == 2) used = hero->skill2(*this, teamIndex, heroIndex);
        else if (ability == 3) {
            used = hero->ultimate(*this, teamIndex, heroIndex);
            if (used) hero->resetRage();
        }

        if (used) {
            teams[teamIndex].energy -= cost;
            cout << "Energy left: " << teams[teamIndex].energy << "\n";
        } else {
            cout << "Ability was cancelled or could not be used. Energy was not spent.\n";
        }

        checkWinnerNow();
    }

    decreaseEndTurnEffects(teamIndex);
}

int Game::chooseActionHero(int teamIndex) {
    cout << "Choose your hero:\n";
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        cout << i + 1 << ") " << h->getName() << " HP: " << h->getHp();
        if (!h->isAlive()) cout << " [DEAD]";
        if (h->disabled) cout << " [CAN NOT ACT]";
        cout << "\n";
    }
    cout << "0) Cancel\n";
    cout << "Choose: ";
    int x = readInt(0, (int)teams[teamIndex].heroes.size());
    if (x == 0) return -1;
    x--;

    if (!teams[teamIndex].heroes[x]->isAlive()) {
        cout << "This hero is dead.\n";
        return -1;
    }
    if (teams[teamIndex].heroes[x]->disabled) {
        cout << "This hero cannot act now.\n";
        return -1;
    }
    return x;
}

int Game::chooseEnemyTarget(int enemyTeam, bool allowHidden) {
    cout << "Choose target from " << teams[enemyTeam].name << ":\n";
    bool hasTarget = false;
    for (int i = 0; i < (int)teams[enemyTeam].heroes.size(); i++) {
        auto h = teams[enemyTeam].heroes[i];
        if (h->isAlive() && (allowHidden || !h->hidden)) {
            cout << i + 1 << ") " << h->getName() << " HP: " << h->getHp();
            if (h->hidden) cout << " [Hidden]";
            cout << "\n";
            hasTarget = true;
        }
    }
    if (!hasTarget) {
        cout << "No valid enemy target.\n";
        return -1;
    }

    cout << "0) Cancel\n";
    cout << "Choose: ";
    int x = readInt(0, (int)teams[enemyTeam].heroes.size());
    if (x == 0) return -1;
    x--;
    if (!teams[enemyTeam].heroes[x]->isAlive() || (!allowHidden && teams[enemyTeam].heroes[x]->hidden)) {
        cout << "Invalid target.\n";
        return -1;
    }
    return x;
}

int Game::chooseAllyTarget(int teamIndex, bool aliveOnly, int exceptIndex) {
    cout << "Choose ally from " << teams[teamIndex].name << ":\n";
    bool hasTarget = false;
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (i == exceptIndex) continue;
        if ((!aliveOnly || h->isAlive()) && h->isAlive()) {
            cout << i + 1 << ") " << h->getName() << " HP: " << h->getHp() << "\n";
            hasTarget = true;
        }
    }
    if (!hasTarget) return -1;

    cout << "0) Cancel\n";
    cout << "Choose: ";
    int x = readInt(0, (int)teams[teamIndex].heroes.size());
    if (x == 0) return -1;
    x--;
    if (x == exceptIndex || x < 0 || x >= (int)teams[teamIndex].heroes.size()) return -1;
    if (aliveOnly && !teams[teamIndex].heroes[x]->isAlive()) return -1;
    return x;
}

int Game::chooseDeadAlly(int teamIndex, int exceptIndex) {
    cout << "Choose dead ally to revive:\n";
    bool hasTarget = false;
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (i != exceptIndex && !h->isAlive()) {
            cout << i + 1 << ") " << h->getName() << "\n";
            hasTarget = true;
        }
    }
    if (!hasTarget) return -1;

    cout << "0) Cancel\n";
    cout << "Choose: ";
    int x = readInt(0, (int)teams[teamIndex].heroes.size());
    if (x == 0) return -1;
    x--;
    if (x == exceptIndex || teams[teamIndex].heroes[x]->isAlive()) return -1;
    return x;
}

int Game::randomAliveIndex(int teamIndex, bool allowHidden, int exceptIndex) {
    vector<int> choices;
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (i == exceptIndex) continue;
        if (h->isAlive() && (allowHidden || !h->hidden)) choices.push_back(i);
    }
    if (choices.empty()) return -1;
    return choices[randomNumber(0, (int)choices.size() - 1)];
}

int Game::lowestAliveIndex(int teamIndex, bool allowHidden) {
    int ans = -1;
    int bestHp = 1000000;
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (h->isAlive() && (allowHidden || !h->hidden)) {
            if (h->getHp() < bestHp) {
                bestHp = h->getHp();
                ans = i;
            }
        }
    }
    return ans;
}

int Game::highestAliveIndex(int teamIndex, bool allowHidden) {
    int ans = -1;
    int bestHp = -1;
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (h->isAlive() && (allowHidden || !h->hidden)) {
            if (h->getHp() > bestHp) {
                bestHp = h->getHp();
                ans = i;
            }
        }
    }
    return ans;
}

int Game::boostedDamage(int teamIndex, int heroIndex, int baseDamage) const {
    if (teamIndex < 0 || heroIndex < 0) return baseDamage;
    auto h = teams[teamIndex].heroes[heroIndex];
    if (h->damageBoostTurns > 0) {
        return (int)round(baseDamage * (1.0 + h->damageBoostPercent));
    }
    return baseDamage;
}

void Game::damageHero(int attackerTeam, int attackerHero, int targetTeam, int targetHero, int amount, bool groupDamage) {
    if (targetTeam < 0 || targetTeam > 1) return;
    if (targetHero < 0 || targetHero >= (int)teams[targetTeam].heroes.size()) return;
    auto h = teams[targetTeam].heroes[targetHero];
    if (!h->isAlive()) return;

    if (h->hidden && !groupDamage) {
        cout << h->getName() << " is hidden. Direct damage did not hit.\n";
        return;
    }

    if (reverseRounds > 0) {
        cout << "Reverse effect: damage became healing!\n";
        int before = h->getHp();
        h->healRaw(amount);
        cout << h->getName() << " healed " << (h->getHp() - before) << " HP.\n";
        return;
    }

    int remaining = amount;
    if (h->shield > 0) {
        int blocked = min(h->shield, remaining);
        h->shield -= blocked;
        remaining -= blocked;
        cout << h->getName() << " shield blocked " << blocked << " damage.\n";
        if (h->shield == 0) h->shieldTurns = 0;
    }

    if (remaining > 0) {
        int before = h->getHp();
        h->damageRaw(remaining);
        cout << h->getName() << " took " << (before - h->getHp()) << " damage. HP = " << h->getHp() << "\n";
        if (!h->isAlive()) {
            cout << "*** " << h->getName() << " died! ***\n";
            h->clearEffects();
        }
    }
}

void Game::healHero(int teamIndex, int heroIndex, int amount) {
    if (teamIndex < 0 || teamIndex > 1) return;
    if (heroIndex < 0 || heroIndex >= (int)teams[teamIndex].heroes.size()) return;
    auto h = teams[teamIndex].heroes[heroIndex];
    if (!h->isAlive()) return;

    if (reverseRounds > 0) {
        cout << "Reverse effect: healing became damage!\n";
        // This is raw damage because it is not really an attack target selection.
        int before = h->getHp();
        h->damageRaw(amount);
        cout << h->getName() << " took " << (before - h->getHp()) << " damage. HP = " << h->getHp() << "\n";
        if (!h->isAlive()) {
            cout << "*** " << h->getName() << " died! ***\n";
            h->clearEffects();
        }
        return;
    }

    int before = h->getHp();
    h->healRaw(amount);
    cout << h->getName() << " healed " << (h->getHp() - before) << " HP. HP = " << h->getHp() << "\n";
}

void Game::reviveHero(int teamIndex, int heroIndex, int hpAmount) {
    if (teamIndex < 0 || teamIndex > 1) return;
    if (heroIndex < 0 || heroIndex >= (int)teams[teamIndex].heroes.size()) return;
    auto h = teams[teamIndex].heroes[heroIndex];
    if (h->isAlive()) return;
    h->reviveWithHp(hpAmount);
    cout << h->getName() << " revived with " << h->getHp() << " HP.\n";
}

void Game::markHero(int teamIndex, int heroIndex, int damageAmount) {
    if (heroIndex < 0 || heroIndex >= (int)teams[teamIndex].heroes.size()) return;
    auto h = teams[teamIndex].heroes[heroIndex];
    if (!h->isAlive()) return;
    h->markTurns = 1;
    h->markedDamage = damageAmount;
    cout << h->getName() << " is marked. Delayed damage will happen next turn.\n";
}

void Game::applyStartEffects(int teamIndex) {
    cout << "\n-- Start effects for " << teams[teamIndex].name << " --\n";

    // Scorpion poison damage
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (h->isAlive() && h->scorpions > 0) {
            int dmg = h->scorpions * 20;
            cout << h->getName() << " is damaged by scorpions: " << dmg << "\n";
            damageHero(-1, -1, teamIndex, i, dmg, true);
        }
    }

    // Serum regeneration
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (h->isAlive() && h->regenTurns > 0) {
            healHero(teamIndex, i, h->regenAmount);
            h->regenTurns--;
            if (h->regenTurns == 0) h->regenAmount = 0;
        }
    }

    // Delayed mark from Taha Big
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (h->isAlive() && h->markTurns > 0) {
            h->markTurns--;
            if (h->markTurns == 0) {
                cout << "Delayed mark activated on " << h->getName() << ".\n";
                if (h->getHp() < h->markedDamage) {
                    damageHero(-1, -1, teamIndex, i, 9999, true);
                } else {
                    damageHero(-1, -1, teamIndex, i, 200, true);
                }
                h->markedDamage = 0;
            }
        }
    }

    // Pouya delayed ultimate
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (h->isAlive() && h->disabled && h->pouyaWait > 0) {
            h->pouyaWait--;
            cout << h->getName() << " is waiting for special attack: " << h->pouyaWait << " turn(s) left.\n";
            if (h->pouyaWait == 0) {
                int enemyTeam = enemyOf(teamIndex);
                int target = randomAliveIndex(enemyTeam, false);
                cout << h->getName() << " returned from hiding!\n";
                if (target != -1) damageHero(teamIndex, i, enemyTeam, target, 450, false);
                h->hidden = false;
                h->disabled = false;
                h->resetRage();
            }
        }
    }
}

void Game::decreaseEndTurnEffects(int teamIndex) {
    for (int i = 0; i < (int)teams[teamIndex].heroes.size(); i++) {
        auto h = teams[teamIndex].heroes[i];
        if (!h->isAlive()) continue;

        if (h->hiddenTurns > 0) {
            h->hiddenTurns--;
            if (h->hiddenTurns == 0 && !h->disabled) {
                h->hidden = false;
                cout << h->getName() << " is no longer hidden.\n";
            }
        }

        if (h->shieldTurns > 0) {
            h->shieldTurns--;
            if (h->shieldTurns == 0) {
                h->shield = 0;
                cout << h->getName() << " shield ended.\n";
            }
        }

        if (h->damageBoostTurns > 0) {
            h->damageBoostTurns--;
            if (h->damageBoostTurns == 0) {
                h->damageBoostPercent = 0.0;
                cout << h->getName() << " damage boost ended.\n";
            }
        }
    }
}

void Game::addRageForAll() {
    for (int t = 0; t < 2; t++) {
        for (auto h : teams[t].heroes) {
            int before = h->getRage();
            h->addRage();
            if (before < h->getUltimateNeed() && h->ultimateReady()) {
                cout << h->getName() << " ultimate is ready!\n";
            }
        }
    }
}

void Game::checkWinnerNow() {
    bool p1Dead = teams[0].allDead();
    bool p2Dead = teams[1].allDead();

    if (p1Dead && p2Dead) {
        winner = 0;
        finished = true;
    } else if (p1Dead) {
        winner = 2;
        finished = true;
    } else if (p2Dead) {
        winner = 1;
        finished = true;
    }
}

bool Game::isFinished() const {
    return finished;
}

void Game::printFinalResult() {
    cout << "\n\n================ GAME OVER ================\n";
    showStatus();
    if (winner == 0) cout << "Result: DRAW\n";
    else if (winner == 1) cout << "Winner: Player 1\n";
    else if (winner == 2) cout << "Winner: Player 2\n";
    else cout << "No result.\n";
}
