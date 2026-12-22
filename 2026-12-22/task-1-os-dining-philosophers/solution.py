import random
import threading
import time

N = 5
MEALS = 3


def philosopher(pid, forks, meals, meals_lock, meals_done):
    left = pid
    right = (pid + 1) % N

    for _ in range(meals):
        # Thinking phase
        time.sleep(random.uniform(0.01, 0.05))

        # Acquire forks in a globally consistent (increasing) order to avoid deadlock
        first = min(left, right)
        second = max(left, right)

        forks[first].acquire()
        forks[second].acquire()

        print(f"Philosopher {pid} picked up forks {first} and {second}, eating...")
        time.sleep(random.uniform(0.01, 0.05))

        forks[second].release()
        forks[first].release()

        with meals_lock:
            meals_done[0] += 1

        print(f"Philosopher {pid} finished a meal and put forks down.")


def main():
    random.seed(42)
    forks = [threading.Semaphore(1) for _ in range(N)]
    meals_lock = threading.Lock()
    meals_done = [0]

    threads = [
        threading.Thread(
            target=philosopher,
            args=(pid, forks, MEALS, meals_lock, meals_done),
        )
        for pid in range(N)
    ]
    for t in threads:
        t.start()
    for t in threads:
        t.join()

    print(f"All philosophers are done. Total meals eaten: {meals_done[0]}")


if __name__ == "__main__":
    main()
