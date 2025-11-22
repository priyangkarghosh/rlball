#pragma once

#pragma pack(push, 1)
struct AgentObservation {
    // self
    int SELF_side;
    float SELF_ownGoalX;
    float SELF_ownGoalY;
    float SELF_targetGoalX;
    float SELF_targetGoalY;

    float SELF_posX;
    float SELF_posY;
    float SELF_velX;
    float SELF_velY;
    float SELF_ang;
    float SELF_angVel;
    float SELF_boostRatio;
    float SELF_driveInput;
    float SELF_steerInput;
    int SELF_isBoosting;
    
    // opponent
    float OPP_posX;
    float OPP_posY;
    float OPP_velX;
    float OPP_velY;
    float OPP_ang;
    float OPP_angVel;
    
    // ball
    float BALL_posX;
    float BALL_posY;
    float BALL_velX;
    float BALL_velY;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct AgentAction {
    float driveInput;
    float steerInput;
    int boostActive;
};
#pragma pack(pop)