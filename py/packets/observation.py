import ctypes

class Observation(ctypes.Structure):
    type = 1
    _fields_ = [
        # SELF
        ("SELF_posX", ctypes.c_float),
        ("SELF_posY", ctypes.c_float),
        ("SELF_velX", ctypes.c_float),
        ("SELF_velY", ctypes.c_float),
        ("SELF_ang", ctypes.c_float),
        ("SELF_aVel", ctypes.c_float),
        ("SELF_boostRatio", ctypes.c_float),
        ("SELF_driveInput", ctypes.c_float),
        ("SELF_steerInput", ctypes.c_float),
        ("SELF_isBoosting", ctypes.c_float),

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
    ]