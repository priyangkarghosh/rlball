from stable_baselines3 import PPO
from stable_baselines3.common.vec_env import VecNormalize, VecMonitor
from stable_baselines3.common.callbacks import CheckpointCallback
import torch
from env import Env
import supersuit as ss
from supersuit.vector.sb3_vector_wrapper import SB3VecEnvWrapper
from scheduler import linear_schedule

# === paths ===
model_path = r"C:\\Users\\PGOSH\Documents\\Projects\\Elec376_F25_group11\\checkpoints_c0\\rlsoc_160000000_steps.zip"
vnorm_path = r"C:\\Users\\PGOSH\Documents\\Projects\\Elec376_F25_group11\\checkpoints_c0\\rlsoc_vecnormalize_160000000_steps.pkl"

# === rebuild environment ===
env = Env()
env = ss.pettingzoo_env_to_vec_env_v1(env)
env = SB3VecEnvWrapper(env)

# load VecNormalize stats from checkpoint
env = VecNormalize.load(vnorm_path, env)
env.training = True
env.norm_obs = True
env.norm_reward = True
env = VecMonitor(env)

# === load checkpointed model ===
model = PPO.load(model_path, env=env, device='cpu')

# reapply learning rate schedule
model.learning_rate = linear_schedule(2e-4, 1e-5)
model.ent_coef = 0.05

# === add checkpointing ===
checkpoint_callback = CheckpointCallback(
    save_freq=5_000_000,
    save_path="./checkpoints_c1/",
    name_prefix="soccer_agent",
    save_replay_buffer=True,
    save_vecnormalize=True,
)

# === continue training ===
model.learn(
    total_timesteps=150_000_000,
    log_interval=10,
    progress_bar=True,
    reset_num_timesteps=False,
    callback=checkpoint_callback
)

# === final save ===
model.save("soccer_agent")
env.save("vec_normalize.pkl")

print("Training complete and model saved.")
env.close()
