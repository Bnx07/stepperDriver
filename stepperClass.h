# include <Arduino.h>

class Stepper {
    private:
        int stepsPerRev;
        float degPerStep; // ? Is calculated based on "stepsPerRev"
        bool delayEnabled;
        int stepDelayMicros;

        int hSignal; // ? high signal
        int lSignal; // ? low signal

        int coil1[2];
        int coil2[2];

        bool inverted;
        int step = 0;
        int steps[4][4];
        
        bool isMoving; // ? rotateDeg and rotateSteps will set as true and save the amount of steps needed in "stepsRemaining"
        int stepsRemaining; // ? If negative, will rotate counterclockwise, this is obtained by inputting negative degrees or steps in rotateDeg or rotateSteps respectively
    
    public:
        void init(int coil1p1, int coil1p2, int coil2p1, int coil2p2, int stepsPerRev, float revsPerSec, bool delayEnabled, bool invertedLogic);
        bool isMovingNow();

        void setPins(int coil1p1, int coil1p2, int coil2p1, int coil2p2);
        void setSteps(int stepsPerRev, float revsPerSec, bool delayEnabled);
        void setInvertedLogic(bool inverted);

        int readStep();
        void rotateDeg(float degrees); // ? Will overwrite the current movement, can be both positive (clockwise) or negative (counterclockwise). Measured in degrees
        void rotateSteps(int steps); // ? Will overwrite the current movement, can be both positive (clockwise) or negative (counterclockwise). Measured in steps

        void writeStep(); // ? In case the stepper motor is rotating, this function will write the next step, otherwise, it will do nothing
        void writeStep(int step);

        void shutdown(); // ? Sets all pins as logical 0 and stops any movement in process
};

void Stepper::init(int coil1p1, int coil1p2, int coil2p1, int coil2p2, int stepsPerRev, float revsPerSec, bool delayEnabled, bool invertedLogic) {
    setPins(coil1p1, coil1p2, coil2p1, coil2p2);
    setSteps(stepsPerRev, revsPerSec, delayEnabled);
    setInvertedLogic(invertedLogic);

    pinMode(coil1p1, OUTPUT);
    pinMode(coil1p2, OUTPUT);
    pinMode(coil2p1, OUTPUT);
    pinMode(coil2p2, OUTPUT);

    this->isMoving = false;
    this->stepsRemaining = 0;
}

bool Stepper::isMovingNow() {
    return this->isMoving;
}

void Stepper::setPins(int coil1p1, int coil1p2, int coil2p1, int coil2p2) {
    this->coil1[0] = coil1p1;
    this->coil1[1] = coil1p2;
    this->coil2[0] = coil2p1;
    this->coil2[1] = coil2p2;
}

void Stepper::setSteps(int stepsPerRev, float revsPerSec, bool delayEnabled) {
    this->stepsPerRev = stepsPerRev;
    this->degPerStep = 360 / stepsPerRev;
    this->stepDelayMicros = round( 1000000 / ( stepsPerRev * revsPerSec )); // ? Is slightly imprecise because of the round
    this->delayEnabled = delayEnabled;
}

void Stepper::setInvertedLogic(bool invertedLogic) {
    if (invertedLogic) {
        this->hSignal = LOW;
        this->lSignal = HIGH;
    } else {
        this->hSignal = HIGH;
        this->lSignal = LOW;
    }

    this->steps[0][0] = this->lSignal;
    this->steps[0][1] = this->hSignal;
    this->steps[0][2] = this->lSignal;
    this->steps[0][3] = this->hSignal;

    this->steps[1][0] = this->lSignal;
    this->steps[1][1] = this->hSignal;
    this->steps[1][2] = this->hSignal;
    this->steps[1][3] = this->lSignal;

    this->steps[2][0] = this->hSignal;
    this->steps[2][1] = this->lSignal;
    this->steps[2][2] = this->hSignal;
    this->steps[2][3] = this->lSignal;

    this->steps[3][0] = this->hSignal;
    this->steps[3][1] = this->lSignal;
    this->steps[3][2] = this->lSignal;
    this->steps[3][3] = this->hSignal;
}

void Stepper::shutdown() {
    this->stepsRemaining = 0;
    this->isMoving = false;

    digitalWrite(coil1[0], this->lSignal);
    digitalWrite(coil1[1], this->lSignal);
    digitalWrite(coil2[0], this->lSignal);
    digitalWrite(coil2[1], this->lSignal);
}

int Stepper::readStep() {
    return this->step;
}

void Stepper::rotateDeg(float degrees) {
    this->stepsRemaining = round(degrees / this->degPerStep); // NOTE: I don't know if this will break because of the int()
    this->isMoving = true;
}

void Stepper::rotateSteps(int steps) {
    this->stepsRemaining = steps;
    this->isMoving = true;
}

void Stepper::writeStep() {
    if (!this->isMoving) {
        return;
    }
    if (this->stepsRemaining > 0) {
        this->writeStep(this->step);
        if (this->step == 3) {
            this->step = 0;
        } else {
            this->step++;
        }
        this->stepsRemaining--;
    } else if (this->stepsRemaining < 0) {
        this->writeStep(this->step);
        if (this->step == 0) {
            this->step = 3;
        } else {
            this->step--;
        }
        this->stepsRemaining++;
    } 
    if (this->stepsRemaining == 0) { // ? This isn't written as an else because this way, isMoving will be set to false in the same loop, instead of in the next one
        this->isMoving = false;
    }
}

void Stepper::writeStep(int step) { // ? The step must be between 0 and 3
    if (step < 0 || step > 3) {
        return;
    }

    digitalWrite(coil1[0], this->steps[step][0]);
    digitalWrite(coil1[1], this->steps[step][1]);
    digitalWrite(coil2[0], this->steps[step][2]);
    digitalWrite(coil2[1], this->steps[step][3]);
    if (this->delayEnabled) delayMicroseconds(this->stepDelayMicros);
}
