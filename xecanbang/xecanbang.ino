
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>

// =====================================================
// WIFI
// =====================================================

const char* ssid = "ESP32_BALANCE";
const char* password = "12345678";

WebServer server(80);

// =====================================================
// MPU6050
// =====================================================

#define MPU_ADDR 0x68

// =====================================================
// MOTOR
// =====================================================

#define IN1 26
#define IN2 27

#define IN3 16
#define IN4 17

#define ENA 25
#define ENB 33

// =====================================================
// PID
// =====================================================

float Kp = 33.9;
float Ki = 3.38;
float Kd = 0.8;
int pwm =0;

// =====================================================
// BALANCE
// =====================================================

float balance_offset = 1.4;

// =====================================================
// MOTOR SMOOTH
// =====================================================

float maxChange = 25;

// =====================================================
// DEADZONE
// =====================================================

float deadband = 0.1;
float startBoost = 47;
// =====================================================
// START
// =====================================================

bool isStarted = false;

// =====================================================
// MPU
// =====================================================

float accAngle = 0;
float gyroRate = 0;
float angle = 0;

// =====================================================
// FILTER
// =====================================================

float accFiltered = 0;
float gyroFiltered = 0;

// =====================================================
// PID
// =====================================================

float error = 0;
float lastError = 0;
float integral = 0;
float output = 0;

// =====================================================
// TIME
// =====================================================
unsigned long lastTime;
unsigned long serialTimer;

 float dt = 0.005;

// =====================================================
// HTML
// =====================================================

String page = R"rawliteral(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport"
content="width=device-width, initial-scale=1">

<style>

body{
background:#111;
color:white;
font-family:Arial;
text-align:center;
}

.slider{
width:85%;
}

.box{
margin:20px;
}

</style>

</head>

<body>

<h2>ESP32 SELF BALANCE</h2>

<div class="box">
<p>Kp:
<span id="kpv"></span></p>

<input type="range"
min="0"
max="50"
step="0.1"
value="33.9"
class="slider"
id="kp">
</div>

<div class="box">
<p>Ki:
<span id="kiv"></span></p>

<input type="range"
min="0"
max="5"
step="0.01"
value="3.38"
class="slider"
id="ki">
</div>

<div class="box">
<p>Kd:
<span id="kdv"></span></p>

<input type="range"
min="0"
max="10"
step="0.1"
value="0.8"
class="slider"
id="kd">
</div>

<div class="box">
<p>Balance Offset:
<span id="offv"></span></p>

<input type="range"
min="-10"
max="10"
step="0.1"
value="1.4"
class="slider"
id="off">
</div>

<div class="box">
<p>Max Change:
<span id="mcv"></span></p>

<input type="range"
min="1"
max="50"
step="1"
value="25"
class="slider"
id="mc">
</div>

<div class="box">
<p>Deadband:
<span id="dbv"></span></p>

<input type="range"
min="0"
max="5"
step="0.1"
value="0.1"
class="slider"
id="db">
</div>
<div class="box">
<p>Start Boost:
<span id="sbv"></span></p>

<input type="range"
min="0"
max="120"
step="1"
value="47"
class="slider"
id="sb">
</div>

<script>

let kp=document.getElementById("kp");
let ki=document.getElementById("ki");
let kd=document.getElementById("kd");

let off=document.getElementById("off");
let mc=document.getElementById("mc");
let db=document.getElementById("db");
let sb = document.getElementById("sb");

function update()
{
    fetch(
    `/set?kp=${kp.value}` +
    `&ki=${ki.value}` +
    `&kd=${kd.value}` +
    `&off=${off.value}` +
    `&mc=${mc.value}` +
    `&db=${db.value}` +
    `&sb=${sb.value}`
    );

    kpv.innerHTML = kp.value;
    kiv.innerHTML = ki.value;
    kdv.innerHTML = kd.value;

    offv.innerHTML = off.value;
    mcv.innerHTML = mc.value;
    dbv.innerHTML = db.value;

    sbv.innerHTML = sb.value;
}

kp.oninput=update;
ki.oninput=update;
kd.oninput=update;

off.oninput=update;
mc.oninput=update;
db.oninput=update;
sb.oninput = update;
update();

</script>

</body>
</html>

)rawliteral";

// =====================================================
// WEB
// =====================================================

void handleRoot()
{
    server.send(200,"text/html",page);
}

void handleSet()
{
    if(server.hasArg("kp"))
        Kp = server.arg("kp").toFloat();

    if(server.hasArg("ki"))
        Ki = server.arg("ki").toFloat();

    if(server.hasArg("kd"))
        Kd = server.arg("kd").toFloat();

    if(server.hasArg("off"))
        balance_offset =
        server.arg("off").toFloat();

    if(server.hasArg("mc"))
        maxChange =
        server.arg("mc").toFloat();

    if(server.hasArg("db"))
        deadband =
        server.arg("db").toFloat();
        if(server.hasArg("sb"))
{
    startBoost = server.arg("sb").toFloat();

    Serial.print("StartBoost = ");
    Serial.println(startBoost);
}

    server.send(200,"text/plain","OK");
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    Wire.begin(21,22);

    Wire.setClock(400000);

    // MPU WAKE

    Wire.beginTransmission(MPU_ADDR);

    Wire.write(0x6B);

    Wire.write(0);

    Wire.endTransmission(true);

    // MOTOR

    pinMode(IN1,OUTPUT);
    pinMode(IN2,OUTPUT);

    pinMode(IN3,OUTPUT);
    pinMode(IN4,OUTPUT);

    pinMode(ENA,OUTPUT);
    pinMode(ENB,OUTPUT);

    stopMotors();

    // WIFI

    WiFi.softAP(ssid,password);

    Serial.println(WiFi.softAPIP());

    server.on("/",handleRoot);

    server.on("/set",handleSet);

    server.begin();

    serialTimer = millis();

    Serial.println("READY");
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
    server.handleClient();

    // =================================================
    // FIXED LOOP 5ms
    // =================================================
if (millis() - lastTime >= 5) { // Chu kỳ 5ms
     unsigned long currentTime = millis();

    float dt =(currentTime - lastTime) / 1000.0;

    lastTime = currentTime;


    // =================================================
    // READ MPU
    // =================================================

    Wire.beginTransmission(MPU_ADDR);

    Wire.write(0x3B);

    Wire.endTransmission(false);

    Wire.requestFrom(MPU_ADDR,14,true);

    if(Wire.available() < 14)
    {
        Serial.println("MPU READ FAIL");
        return;
    }

    int16_t AcX =
    Wire.read()<<8 | Wire.read();

    int16_t AcY =
    Wire.read()<<8 | Wire.read();

    int16_t AcZ =
    Wire.read()<<8 | Wire.read();

    Wire.read();
    Wire.read();

    int16_t GyX =
    Wire.read()<<8 | Wire.read();

    int16_t GyY =
    Wire.read()<<8 | Wire.read();

    int16_t GyZ =
    Wire.read()<<8 | Wire.read();

    float rawAccAngle = atan2(-AcX, AcZ)* 180.0 / PI;

    accFiltered =  0.2 * accFiltered +  0.8 * rawAccAngle;

    accAngle = accFiltered;

    float rawGyroRate = GyY / 131.0;

    gyroFiltered =0.2 * gyroFiltered +  0.8 * rawGyroRate;

    gyroRate = gyroFiltered;

    angle =  0.99 *  (angle + gyroRate * dt)  +   0.01 *   accAngle;

    // =================================================
    // START CONDITION
    // =================================================

    if(!isStarted && abs(angle - balance_offset) < 2 )
    {
        isStarted = true;

        integral = 0;
        lastError = 0;

        Serial.println("START");
    }

    // =================================================
    // PID
    // =================================================

    if(isStarted)
    {
        // =============================================
        // FALL PROTECTION
        // =============================================

        if(abs(angle - balance_offset) > 40)
        {
            stopMotors();

            isStarted = false;

            integral = 0;

            Serial.println("FALL");

            return;
        }

        // =============================================
        // ERROR
        // =============================================

        error = angle - balance_offset;

        // =============================================
        // INTEGRAL
        // =============================================

        integral +=  error * dt;

        integral =constrain( integral,-50,  50);

        // =============================================
        // DERIVATIVE
        // =============================================

        float derivative = (error - lastError) / dt;

        lastError = error;

        // =============================================
        // PID
        // =============================================

        output =  - (Kp * error    +   Ki * integral  +  Kd * derivative  );

        // =============================================
        // DEADBAND
        // =============================================

        if(abs(error) < deadband)
        {
            output =0;
        }

        // =============================================
        // SMOOTH PWM
        // =============================================

        static float lastOutput = 0;

        float change = output - lastOutput;

        change = constrain( change, -maxChange, maxChange);

        output = lastOutput + change;

        lastOutput = output;

        // =============================================
        // LIMIT
        // =============================================

        output =   constrain(   output,   -255,   255);

        controlMotor(output);
    }

    // =================================================
    // DEBUG
    // =================================================

    if(millis() - serialTimer >= 100)
    {
        serialTimer = millis();

        Serial.print("Angle: ");
        Serial.print(angle);

        Serial.print(" | output ");
        Serial.print(output);

        Serial.print(" | PWM: ");
        Serial.print(pwm);

        Serial.print(" | Error: ");
        Serial.print(error);
     Serial.print(" | acc: ");
        Serial.print(" ");
        Serial.print(accAngle);
        Serial.print(" ");
         Serial.print(" | gyro: ");
        Serial.print(gyroRate);
        Serial.println(" ");

    }
}
}


// =====================================================
// MOTOR
// =====================================================

void controlMotor(float speedVal)
{
    pwm =abs((int)speedVal);

    pwm = constrain(pwm,0,255);
    if(pwm > 10 && pwm < startBoost)
{
    pwm = startBoost;
}

    // FORWARD

    if(speedVal > 0)
    {
        digitalWrite(IN1,LOW);
        digitalWrite(IN2,HIGH);

        digitalWrite(IN3,HIGH);
        digitalWrite(IN4,LOW);
    }

    // BACKWARD

    else if(speedVal < 0)
    {
        digitalWrite(IN1,HIGH);
        digitalWrite(IN2,LOW);

        digitalWrite(IN3,LOW);
        digitalWrite(IN4,HIGH);
    }

    else
    {
        stopMotors();
        return;
    }

    analogWrite(ENA,pwm);
    analogWrite(ENB,pwm);
}

// =====================================================
// STOP
// =====================================================

void stopMotors()
{
    analogWrite(ENA,0);
    analogWrite(ENB,0);

    digitalWrite(IN1,LOW);
    digitalWrite(IN2,LOW);

    digitalWrite(IN3,LOW);
    digitalWrite(IN4,LOW);
}

