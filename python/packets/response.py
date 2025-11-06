import ctypes

class Response(ctypes.Structure):
    _fields_ = [
        ("driveInput", ctypes.c_float),
        ("steerInput", ctypes.c_float),
        ("boostActive", ctypes.c_uint32), # bool
    ]