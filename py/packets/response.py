import ctypes

class Response(ctypes.Structure):
    type = 2
    _fields_ = [
        ("driveInput", ctypes.c_float),
        ("steerInput", ctypes.c_float),
        ("boostActive", ctypes.c_uint32), # bool
    ]