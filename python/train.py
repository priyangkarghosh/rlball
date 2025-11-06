from python.packets.response import Response
from python.pipeline.channel import Channel
from python.packets.observation import Observation
from python.pipeline.packet import Packet

channel = Channel("ppo")
channel.open()

while True:
    pkt = channel.receive_packet()  # blocking
    if not pkt or pkt.type != Observation.id: continue

    # parse observation
    obs = Observation.from_buffer_copy(pkt.payload)

    # training step

    #
    resp = Response()
    resp.driveInput = 1.0 # idk whatever the model says, what i was thinking was we could just have the model return three numbers
    resp.steerInput = 0.0 
    resp.boostActive = False

    # convert to Packet and send back
    resp_pkt = Packet(payload=bytes(resp), type_=Response.id)
    channel.send_packet(resp_pkt)
