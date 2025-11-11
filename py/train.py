import torch
import supersuit as ss
from supersuit.vector.sb3_vector_wrapper import SB3VecEnvWrapper
from env import Env
from scheduler import linear_schedule
from stable_baselines3 import PPO
from stable_baselines3.common.vec_env import VecNormalize, VecMonitor
from stable_baselines3.common.callbacks import CheckpointCallback

# create env
env = Env()
env = ss.pettingzoo_env_to_vec_env_v1(env)
env = SB3VecEnvWrapper(env)
env = VecNormalize(env, norm_obs=True, norm_reward=True, clip_obs=10.0)
env = VecMonitor(env)

# create model
policy_kwargs = dict(
    activation_fn=torch.nn.Tanh,
    net_arch=dict(pi=[128, 128], vf=[256, 256])
)

gamma = 0.99
n_steps = 1024  # or 2048
batch_size = 1024  # must be ≤ n_steps * n_envs
model = PPO(
    "MlpPolicy", 
    env, 
    n_epochs=5,
    policy_kwargs=policy_kwargs,
    learning_rate=linear_schedule(1e-3, 1e-5),
    ent_coef=0.08,
    vf_coef=0.5,
    gamma=gamma,
    verbose=1,
    batch_size=batch_size,
    n_steps=n_steps,
    device="cpu",
)

# create checkpoint and start training
checkpoint_callback = CheckpointCallback(
    save_freq=5_000_000,
    save_path="./checkpoints/",
    name_prefix="soccer_agent",
    save_replay_buffer=True,
    save_vecnormalize=True
)

model.learn(
    total_timesteps=150_000_000, 
    log_interval=20, 
    progress_bar=True,
    callback=checkpoint_callback
)

model.save("soccer_agent")
env.save("vec_normalize.pkl")  # type: ignore

print("Training complete and model saved.")
env.close()
