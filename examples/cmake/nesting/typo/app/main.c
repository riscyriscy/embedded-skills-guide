int sensor_read(void);
int main(void) { return sensor_read() == 7 ? 0 : 1; }
