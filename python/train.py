from stable_baselines3 import PPO
from soccer_env import CppSoccerSelfPlayEnv

env = CppSoccerSelfPlayEnv()

model = PPO("MlpPolicy", env, verbose=1)
model.learn(total_timesteps=1e6)

model.save("soccer_agent")
print("✅ Training complete and model saved.")
env.close()
