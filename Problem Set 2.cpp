#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <mutex>
#include <semaphore>
#include <chrono>
#include <random>

using namespace std;

struct Dungeon {
    bool active = false;
    int totalParties = 0;
    int totalTime = 0;
};

mutex printMutex;
mutex dataMutex; 
counting_semaphore<>* dungeonSemaphore;
vector<Dungeon> dungeons;

int tanksAvailable, healersAvailable, dpsAvailable;

int getRandomDuration(int t1, int t2) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(t1, t2);
    return dist(gen);
}

void dungeonRun(int partyId, int t1, int t2) {
    dungeonSemaphore->acquire();

    int assignedDungeon = -1;

    { 
        lock_guard<mutex> lock(dataMutex);
        for (int i = 0; i < dungeons.size(); ++i) {
            if (!dungeons[i].active) {
                dungeons[i].active = true;
                assignedDungeon = i;
                break;
            }
        }

        tanksAvailable--;
        healersAvailable--;
        dpsAvailable -= 3;

        cout << "Party " << partyId + 1 << " enters Dungeon " << assignedDungeon + 1 << endl;
        cout << "Live Player Count = Tanks: " << tanksAvailable
            << " | Healers: " << healersAvailable
            << " | DPS: " << dpsAvailable << endl;
    }

    int duration = getRandomDuration(t1, t2);
    this_thread::sleep_for(chrono::seconds(duration));

    {
        lock_guard<mutex> lock(dataMutex);

        dungeons[assignedDungeon].active = false;
        dungeons[assignedDungeon].totalParties++;
        dungeons[assignedDungeon].totalTime += duration;

        cout << "Party " << partyId + 1 << " exits Dungeon " << assignedDungeon + 1 << endl;
        cout << "Live Player Count -> Tanks: " << tanksAvailable
            << " | Healers: " << healersAvailable
            << " | DPS: " << dpsAvailable << endl;
    }

    dungeonSemaphore->release();
}

int main() {
    int n, t, h, d, t1, t2;

    cout << "Enter number of dungeon instances (n): ";
    cin >> n;
    cout << "Enter number of tanks (t): ";
    cin >> t;
    cout << "Enter number of healers (h): ";
    cin >> h;
    cout << "Enter number of DPS (d): ";
    cin >> d;
    cout << "Enter minimum dungeon time (t1): ";
    cin >> t1;
    cout << "Enter maximum dungeon time (t2): ";
    cin >> t2;

    tanksAvailable = t;
    healersAvailable = h;
    dpsAvailable = d;

    int numParties = min({ t, h, d / 3 });

    cout << "\nTotal possible parties formed: " << numParties << "\n\n";

    dungeons.resize(n);
    counting_semaphore<> sem(n);
    dungeonSemaphore = &sem;

    cout << "Initial Dungeon Status:\n";
    for (int i = 0; i < n; ++i)
        cout << "Dungeon " << i + 1 << ": empty\n";
    cout << endl;

    vector<thread> threads;

    for (int i = 0; i < numParties; ++i) {
        threads.emplace_back(dungeonRun, i, t1, t2);
        this_thread::sleep_for(chrono::milliseconds(200));
    }

    for (auto& th : threads)
        th.join();

    cout << "\n--- Summary ---\n";
    for (int i = 0; i < n; ++i) {
        cout << "Dungeon " << i + 1
            << " served " << dungeons[i].totalParties
            << " parties, total time " << dungeons[i].totalTime << "s\n";
    }

    cout << "\nFinal Player Count = Tanks: " << tanksAvailable
        << " | Healers: " << healersAvailable
        << " | DPS: " << dpsAvailable << endl;

    return 0;
}
