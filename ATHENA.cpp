/*
 * ATHENA Stepper Motor Control System
 * 
 * This program controls a stepper motor through serial commands to rotate to specific angles.
 * The motor can move in precise increments and be positioned at exact angles between 0-70 degrees.
 * 
 * Hardware Requirements:
 * - Arduino board
 * - Stepper motor driver
 * - Stepper motor
 * - Power supply (42V, 3A as noted below)
 * 
 * Wiring:
 * - Pin 2: STEP signal to motor driver
 * - Pin 3: DIRECTION signal to motor driver  
 * - Pin 4: ENABLE signal to motor driver (LOW = enabled, HIGH = disabled)
 */

// Motor driver power settings - configure your driver to these values
// Set Voltage to 42 V
// Set Current to 3 A

// Include the AccelStepper library for smooth motor control
#include <AccelStepper.h>

// Pin definitions for motor driver connections
#define STEP_PIN 2              // Pin that sends step pulses to the motor driver
#define DIR_PIN 3               // Pin that controls rotation direction
#define ENABLE_PIN 4            // Pin that enables/disables the motor driver
#define MOTOR_INTERFACE_TYPE 1  // Type 1 = External driver (step/direction pins)

// Create stepper motor object with the defined pins
AccelStepper stepper(MOTOR_INTERFACE_TYPE, STEP_PIN, DIR_PIN);

// Motor specifications and movement parameters
const int PULSES_PER_REV = 6400;    // Total steps for one full 360° rotation (motor + driver microstepping)
int stepAngle = 5;                  // Default angle increment for each step command (degrees)
long stepSize;                      // Number of motor steps needed for the stepAngle (calculated)
const int MAX_ANGLE = 70;           // Maximum allowed angle to prevent over-rotation (degrees)
long maxPosition;                   // Maximum motor position in steps (calculated)

// Current motor state tracking variables
long currentPosition = 0;           // Current motor position in steps (0 = home position)
int currentAngle = 0;               // Current motor angle in degrees (0 = home position)

/*
 * Function: updateStepValues
 * Purpose: Recalculates step size and max position when step angle changes
 * Called whenever the user changes the degree increment setting
 */
void updateStepValues() 
{
  // Calculate how many motor steps are needed for the current step angle
  stepSize = (long)PULSES_PER_REV * stepAngle / 360;
  
  // Calculate the maximum position in steps for the 70-degree limit
  maxPosition = (long)PULSES_PER_REV * MAX_ANGLE / 360;
}

/*
 * Function: setup
 * Purpose: Initialize the system when Arduino starts up
 * Runs once at power-on or reset
 */
void setup() 
{
  // Initialize serial communication for user commands and feedback
  Serial.begin(9600);
  
  // Configure motor movement parameters
  stepper.setMaxSpeed(533);         // Maximum speed in steps per second
  stepper.setAcceleration(50);      // Acceleration/deceleration rate in steps per second²
  
  // Configure the enable pin and turn on the motor driver
  pinMode(ENABLE_PIN, OUTPUT);      // Set enable pin as output
  digitalWrite(ENABLE_PIN, LOW);    // Enable the motor driver (LOW = enabled)
  
  // Set the starting position as zero (home position)
  stepper.setCurrentPosition(0);

  // Display welcome message and prompt for user input
  Serial.println("----- Welcome to ATHENA -----");
  Serial.println("Enter degree increment (e.g., 5, 10, 15, ...):");

  // Wait for user to enter a degree increment value
  while (Serial.available() == 0) 
  {
    delay(10);
  }
  
  // Read the degree increment from user input
  stepAngle = Serial.parseInt();
  
  // Clear any remaining characters in serial buffer to prevent interference
  while (Serial.available() > 0) 
  {
    Serial.read();
  }
  
  // Calculate step values based on the user's input
  updateStepValues();

  // Confirm the setting and display the control menu
  Serial.print("Using step angle: ");
  Serial.println(stepAngle);

  Serial.println("\nAction Complete.");
  printMenu(); 
}

/*
 * Function: printMenu
 * Purpose: Display the available control commands to the user
 * Called after setup and after each command execution
 */
void printMenu() 
{
  Serial.println("\n--- Controls ---");
  Serial.println("D = Increment angle");         // Move forward by stepAngle degrees
  Serial.println("A = Decrement angle");         // Move backward by stepAngle degrees
  Serial.println("S = Set custom angle");        // Jump directly to a specific angle
  Serial.println("W = Change degree increment"); // Change the stepAngle value
  Serial.println("R = Reset to origin");         // Return to 0 degrees (home position)
  Serial.println("----------------\n");
}

/*
 * Function: loop
 * Purpose: Main program loop that continuously checks for and processes user commands
 * Runs continuously after setup() completes
 */
void loop() 
{
  // Check if there's a command waiting in the serial buffer
  if (Serial.available()) 
  {
    // Read the command and convert to uppercase for consistency
    char command = toupper(Serial.read());
    
    // Clear any remaining characters in serial buffer to prevent command interference
    while (Serial.available() > 0) 
    {
      Serial.read();
    }

    // Process the 'D' command: Increment angle (move forward)
    if (command == 'D') 
    {
      // Check if moving forward won't exceed the maximum angle limit
      if (currentPosition + stepSize <= maxPosition) 
      {
        currentPosition += stepSize;    // Move motor forward by stepSize steps
        currentAngle += stepAngle;      // Update angle tracking
      } 
      else 
      {
        // If at max angle, automatically reset to home position
        Serial.println("Max angle reached, resetting to zero.");
        currentPosition = 0;            // Reset position to home
        currentAngle = 0;               // Reset angle to zero
      }
    } 
    // Process the 'A' command: Decrement angle (move backward)
    else if (command == 'A') 
    {
      // Check if moving backward won't go below zero degrees
      if (currentPosition - stepSize >= 0) 
      {
        currentPosition -= stepSize;    // Move motor backward by stepSize steps
        currentAngle -= stepAngle;      // Update angle tracking
      } 
      else 
      {
        // Already at minimum angle, don't move
        Serial.println("Already at minimum angle.");
        return; 
      }
    } 
    // Process the 'R' command: Reset to origin (home position)
    else if (command == 'R') 
    {
      currentPosition = 0;              // Set position back to home
      currentAngle = 0;                 // Set angle back to zero degrees
    } 
    // Process the 'S' command: Set custom angle (jump to specific position)
    else if (command == 'S') 
    {
      Serial.println("Enter custom angle (0-70):");
      
      // Wait for user to enter the desired angle
      while (Serial.available() == 0) 
      {
        delay(10);
      }
      
      // Read the custom angle from user input
      int customAngle = Serial.parseInt();
      
      // Clear any remaining characters in serial buffer
      while (Serial.available() > 0) 
      {
        Serial.read();
      }

      // Validate that the angle is within acceptable range
      if (customAngle >= 0 && customAngle <= MAX_ANGLE) 
      {
        currentAngle = customAngle;     // Update angle tracking
        // Calculate the motor position needed for this angle
        currentPosition = (long)PULSES_PER_REV * customAngle / 360;
      } 
      else 
      {
        // Invalid angle entered, don't move
        Serial.println("Invalid angle. Must be between 0 and 70.");
        return;
      }
    } 
    // Process the 'W' command: Change degree increment (change stepAngle)
    else if (command == 'W') 
    {
      Serial.println("Enter new degree increment:");
      
      // Wait for user to enter new step angle value
      while (Serial.available() == 0) 
      {
        delay(10);
      }
      
      // Read the new step angle from user input
      stepAngle = Serial.parseInt();
      
      // Clear any remaining characters in serial buffer
      while (Serial.available() > 0) 
      {
        Serial.read();
      }
      
      // Recalculate step values with the new increment
      updateStepValues();
      Serial.print("Updated step angle to: ");
      Serial.println(stepAngle);
    } 
    // Handle invalid commands
    else 
    {
      Serial.println("Invalid command.");
      printMenu();       
      return;
    }

    // Display current position after processing any valid command
    Serial.print("Current Angle: ");
    Serial.println(currentAngle);

    // Execute the motor movement to the new position
    stepper.moveTo(currentPosition);    // Set target position
    stepper.runToPosition();            // Move motor to target (blocking - waits until complete)

    // Indicate completion and show menu for next command
    Serial.println("\nAction