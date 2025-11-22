import os
import gymnasium as gym
import numpy as np
from stable_baselines3.common.vec_env import DummyVecEnv, VecNormalize
from stable_baselines3 import PPO

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

# model path
# -> these files will get copied into the build folder
# -> this should essentially just be the name of the file
MODEL_PATH = "./rlsoc.zip"
VN_PATH = "./vec_normalize.pkl"

# create dummy env for inference
OBS_SIZE = 25 # len(AgentObservation._fields)
ACT_SIZE = 18 # 3 * 3 * 2
class DummyEnv(gym.Env):
    def __init__(self):
        super().__init__()
        self.observation_space = gym.spaces.Box(low=-1e6, high=1e6, shape=(OBS_SIZE,), dtype=np.float32)
        self.action_space = gym.spaces.Discrete(ACT_SIZE)
    def reset(self, seed=None): return np.zeros((OBS_SIZE,), dtype=np.float32), {}
    def step(self, action): raise NotImplementedError()

# wrap with vec env and load normalization stats
base_env = DummyVecEnv([lambda: DummyEnv()])
env = VecNormalize.load(os.path.join(BASE_DIR, VN_PATH), base_env)
env.training = False
env.norm_reward = False

# load model
model = PPO.load(os.path.join(BASE_DIR, MODEL_PATH), device="cpu")

# int to agent inputs
def decode_action(a: int) -> tuple[int, int, int]:
    mapping = [-1, 0, 1]
    drive = mapping[a // 6]
    steer = mapping[(a // 2) % 3]
    boost = a % 2
    return drive, steer, boost

# function to run inference
def run_inference(obs) -> tuple[int, int, int]:
    # convert to numpy if needed
    if not isinstance(obs, np.ndarray):
        obs = np.array(obs, dtype=np.float32)
    
    # ensure correct shape
    if obs.shape != (OBS_SIZE,):
        raise ValueError(f"Expected observation shape ({OBS_SIZE},), got {obs.shape}")
    
    # normalize obs
    obs_normalized = env.normalize_obs(obs.reshape(1, -1))
    
    # return action
    action, _ = model.predict(obs_normalized, deterministic=True)
    return decode_action(int(action[0]))