from stable_baselines3 import PPO
from stable_baselines3.common.vec_env import VecNormalize, VecMonitor
import torch
from env import Env
import supersuit as ss
from supersuit.vector.sb3_vector_wrapper import SB3VecEnvWrapper
from scheduler import linear_schedule

env = Env()
env = ss.pettingzoo_env_to_vec_env_v1(env)
env = SB3VecEnvWrapper(env)

env = VecNormalize.load("vec_normalize.pkl", env)
env.training = True  # Re-enable training mode
env.norm_reward = True

env = VecMonitor(env)

# Load the saved model
model = PPO.load("soccer_agent", env=env)

# The learning rate schedule will restart from the beginning
# If you want to continue with scheduling, you need to set it again
model.learning_rate = linear_schedule(1e-4, 2e-5)

# Continue training for additional timesteps
model.learn(total_timesteps=3_300_000, log_interval=10, progress_bar=True, reset_num_timesteps=False)

model.save("soccer_agent")
env.save("vec_normalize.pkl")
print("Training complete and model saved.")
env.close()