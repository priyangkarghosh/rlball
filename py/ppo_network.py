import torch
import torch.nn as nn
import torch.nn.functional as F
from torch.distributions import Categorical
import numpy as np

class PPONetwork(nn.Module):
    """
    Actor-Critic network for PPO.
    Actor outputs action probabilities.
    Critic outputs state value estimate.
    """
    def __init__(self, obs_dim=13, action_dim=18, hidden_dim=256):
        super(PPONetwork, self).__init__()
        
        # Shared feature extraction layers
        self.shared = nn.Sequential(
            nn.Linear(obs_dim, hidden_dim),
            nn.ReLU(),
            nn.Linear(hidden_dim, hidden_dim),
            nn.ReLU()
        )
        
        # Actor head (policy)
        self.actor = nn.Sequential(
            nn.Linear(hidden_dim, hidden_dim),
            nn.ReLU(),
            nn.Linear(hidden_dim, action_dim)
        )
        
        # Critic head (value function)
        self.critic = nn.Sequential(
            nn.Linear(hidden_dim, hidden_dim),
            nn.ReLU(),
            nn.Linear(hidden_dim, 1)
        )
        
    def forward(self, x):
        """Forward pass through network"""
        features = self.shared(x)
        action_logits = self.actor(features)
        value = self.critic(features)
        return action_logits, value
    
    def get_action(self, state, deterministic=False):
        """
        Sample action from policy.
        Returns action, log probability, and value estimate.
        """
        state_tensor = torch.FloatTensor(state).unsqueeze(0)
        
        with torch.no_grad():
            action_logits, value = self.forward(state_tensor)
            action_probs = F.softmax(action_logits, dim=-1)
            dist = Categorical(action_probs)
            
            if deterministic:
                action = torch.argmax(action_probs, dim=-1)
            else:
                action = dist.sample()
            
            log_prob = dist.log_prob(action)
        
        return action.item(), log_prob.item(), value.item()
    
    def evaluate_actions(self, states, actions):
        """
        Evaluate actions for training.
        Returns log probabilities, values, and entropy.
        """
        action_logits, values = self.forward(states)
        action_probs = F.softmax(action_logits, dim=-1)
        dist = Categorical(action_probs)
        
        log_probs = dist.log_prob(actions)
        entropy = dist.entropy()
        
        return log_probs, values.squeeze(-1), entropy