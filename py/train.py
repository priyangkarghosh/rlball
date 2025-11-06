from stable_baselines3 import PPO
from env import Env

env = Env()
model = PPO("MlpPolicy", env, verbose=1)
model.learn(total_timesteps=10_000)

model.save("soccer_agent")
print("Training complete and model saved.")
env.close()
