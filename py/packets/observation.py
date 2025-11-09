import ctypes
import numpy as np

class Observation(ctypes.Structure):
    type = 1
    _fields_ = [
        # SELF
        ("SELF_side", ctypes.c_int),
        ("SELF_posX", ctypes.c_float),
        ("SELF_posY", ctypes.c_float),
        ("SELF_velX", ctypes.c_float),
        ("SELF_velY", ctypes.c_float),
        ("SELF_ang", ctypes.c_float),
        ("SELF_aVel", ctypes.c_float),
        ("SELF_boostRatio", ctypes.c_float),
        ("SELF_driveInput", ctypes.c_float),
        ("SELF_steerInput", ctypes.c_float),
        ("SELF_isBoosting", ctypes.c_int),

        # OPPOSITION
        ("OPP_posX", ctypes.c_float),
        ("OPP_posY", ctypes.c_float),
        ("OPP_velX", ctypes.c_float),
        ("OPP_velY", ctypes.c_float),
        ("OPP_ang", ctypes.c_float),
        ("OPP_aVel", ctypes.c_float),

        # BALL
        ("BALL_posX", ctypes.c_float),
        ("BALL_posY", ctypes.c_float),
        ("BALL_velX", ctypes.c_float),
        ("BALL_velY", ctypes.c_float),

        # RL
        ("reward", ctypes.c_float),
        ("terminated", ctypes.c_int),
        ("truncated", ctypes.c_int),
    ]
    
    def to_numpy(self) -> np.ndarray:        
        return np.array([
            self.SELF_side,
            self.SELF_posX, self.SELF_posY,
            self.SELF_velX, self.SELF_velY,
            self.SELF_ang, self.SELF_aVel,
            self.SELF_boostRatio, self.SELF_driveInput,
            self.SELF_steerInput, self.SELF_isBoosting,
            self.OPP_posX, self.OPP_posY,
            self.OPP_velX, self.OPP_velY,
            self.OPP_ang, self.OPP_aVel,
            self.BALL_posX, self.BALL_posY,
            self.BALL_velX, self.BALL_velY,
        ], dtype=np.float32)