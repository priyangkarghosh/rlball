from soccer_env import CppSoccerEnv

print("Connecting...")
env = CppSoccerEnv()
print("Connected!")

obs, _ = env.reset()
print("Got obs:", obs)

for i in range(5):
    obs, reward, done, _, _ = env.step(0)
    print(f"Step {i}: obs={obs}, reward={reward}, done={done}")

env.close()
print("Closed cleanly.")