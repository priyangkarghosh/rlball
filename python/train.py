from stable_baselines3 import PPO
from soccer_env import CppSoccerSelfPlayEnv
from stable_baselines3.common.monitor import Monitor
from stable_baselines3.common.vec_env import DummyVecEnv, VecNormalize

def make_env():
    env = CppSoccerSelfPlayEnv()
    env = Monitor(env)  # 👈 wrap before VecNormalize
    return env

env = DummyVecEnv([make_env])
env = VecNormalize(env, norm_obs=True, norm_reward=True)

model = PPO("MlpPolicy", env, verbose=1)
model.learn(total_timesteps=1_000_000)

model.save("soccer_agent")
print("✅ Training complete and model saved.")
env.close()
