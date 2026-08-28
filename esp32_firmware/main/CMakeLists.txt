idf_component_register(SRCS "main.c" "motor_control.c" "imu_sensor.c" "ultrasonic.c" "communication.c" "safety.c"
                       INCLUDE_DIRS "."
                       REQUIRES driver)
