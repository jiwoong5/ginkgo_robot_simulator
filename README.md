# Street Cleaner Robot

거리 청소 로봇 시뮬레이션 패키지 (TurtleBot3 Waffle 베이스)

## 개요

이 로봇은 거리의 껌과 은행열매 잔해를 제거하는 자율 청소 로봇입니다.

### 주요 기능

- **자율 주행**: LiDAR 기반 SLAM 및 Navigation
- **객체 인식**: RGB-D 카메라 + YOLO11로 껌/은행열매 감지
- **청소 시스템**: 
  - 고압 분사 노즐 (껌 제거)
  - 흡입 장치 (잔해 수거)

## 센서 구성

### 1. 2D LiDAR (LDS-01/02)
- **위치**: 로봇 상단 중앙
- **토픽**: `/scan`
- **용도**: SLAM, 장애물 회피, 맵핑

### 2. RGB-D 카메라 (RealSense D435)
- **위치**: 전면 상단 (15도 하향)
- **토픽**: 
  - `/camera/rgb/image_raw` - RGB 이미지
  - `/camera/depth/image_raw` - Depth 이미지
  - `/camera/depth/points` - Point Cloud
- **용도**: 객체 감지, 거리 측정, 3D 인식

### 3. IMU
- **위치**: 베이스 링크 중심
- **토픽**: `/imu/data`
- **용도**: 자세 추정, 오도메트리 보정

### 4. Wheel Encoder
- **토픽**: `/odom`
- **용도**: 위치 추정, 속도 제어

## 청소 시스템

### 분사 노즐
- **위치**: 전면 하단 (카메라와 같은 방향)
- **서비스**: `/cleaning_system/spray` (std_srvs/SetBool)
- **상태 토픽**: `/cleaning_system/spray_status`

### 흡입 장치
- **위치**: 전면 하단 (분사 노즐 옆)
- **서비스**: `/cleaning_system/suction` (std_srvs/SetBool)
- **상태 토픽**: `/cleaning_system/suction_status`

## 빌드 및 실행

### 빌드
```bash
cd ~/ros2_ws/src
# 이 패키지를 복사
colcon build --packages-select street_cleaner_robot
source install/setup.bash
```

### Gazebo 시뮬레이션 실행
```bash
ros2 launch street_cleaner_robot gazebo.launch.py
```

### 로봇 제어
```bash
# 키보드로 제어 (teleop)
ros2 run teleop_twist_keyboard teleop_twist_keyboard

# 청소 시스템 테스트
# 분사 ON
ros2 service call /cleaning_system/spray std_srvs/srv/SetBool "{data: true}"

# 분사 OFF
ros2 service call /cleaning_system/spray std_srvs/srv/SetBool "{data: false}"

# 흡입 ON
ros2 service call /cleaning_system/suction std_srvs/srv/SetBool "{data: true}"

# 흡입 OFF
ros2 service call /cleaning_system/suction std_srvs/srv/SetBool "{data: false}"
```

## 작업 시나리오

### 1단계: 대상 감지
```python
# RGB 이미지로 YOLO11 객체 인식
# 토픽: /camera/rgb/image_raw
# 결과: 껌/은행열매 바운딩 박스
```

### 2단계: 거리 추정
```python
# Depth 정보로 3D 좌표 계산
# 토픽: /camera/depth/image_raw
# 결과: 카메라 기준 (x, y, z)
```

### 3단계: 목표 위치 계산
```python
# 카메라 좌표 → 로봇 베이스 좌표 변환
# TF 사용: camera_optical_frame → base_footprint
# 결과: 로봇이 이동할 목표 위치
```

### 4단계: 이동 및 정렬
```bash
# Navigation2 사용
ros2 run nav2_simple_commander ...
# 또는 직접 /cmd_vel 제어
```

### 5단계: 청소 작업
```bash
# 1. 분사 활성화 (3초)
ros2 service call /cleaning_system/spray std_srvs/srv/SetBool "{data: true}"
sleep 3
ros2 service call /cleaning_system/spray std_srvs/srv/SetBool "{data: false}"

# 2. 흡입 활성화 (2초)
ros2 service call /cleaning_system/suction std_srvs/srv/SetBool "{data: true}"
sleep 2
ros2 service call /cleaning_system/suction std_srvs/srv/SetBool "{data: false}"
```

## SLAM 및 Navigation 설정

### SLAM (Cartographer 또는 SLAM Toolbox)
```bash
# SLAM Toolbox 실행
ros2 launch slam_toolbox online_async_launch.py

# 맵 저장
ros2 run nav2_map_server map_saver_cli -f ~/maps/street_map
```

### Navigation2
```bash
# Navigation2 실행 (저장된 맵 사용)
ros2 launch nav2_bringup navigation_launch.py \
  use_sim_time:=True \
  map:=~/maps/street_map.yaml
```

## YOLO11 통합 (예정)

카메라 토픽을 YOLO11 노드로 연결:
```bash
# YOLO11 노드 실행
ros2 run yolo_ros yolo_detector \
  --ros-args \
  -p image_topic:=/camera/rgb/image_raw \
  -p model:=yolo11n.pt \
  -p classes:=[gum,ginkgo_nut]
```

## 파일 구조

```
street_cleaner_robot/
├── CMakeLists.txt
├── package.xml
├── README.md
├── urdf/
│   └── street_cleaner.urdf      # 로봇 모델 정의
├── launch/
│   └── gazebo.launch.py         # Gazebo 실행 파일
├── worlds/
│   └── street_environment.world # 시뮬레이션 환경
├── src/
│   └── cleaning_system_plugin.cpp  # 청소 시스템 플러그인
└── config/
    └── (navigation params 등)
```

## 주요 토픽 정리

| 토픽 | 타입 | 설명 |
|------|------|------|
| `/scan` | sensor_msgs/LaserScan | LiDAR 데이터 |
| `/camera/rgb/image_raw` | sensor_msgs/Image | RGB 이미지 |
| `/camera/depth/image_raw` | sensor_msgs/Image | Depth 이미지 |
| `/camera/depth/points` | sensor_msgs/PointCloud2 | Point Cloud |
| `/imu/data` | sensor_msgs/Imu | IMU 데이터 |
| `/odom` | nav_msgs/Odometry | 오도메트리 |
| `/cmd_vel` | geometry_msgs/Twist | 속도 명령 |
| `/cleaning_system/spray_status` | std_msgs/Bool | 분사 상태 |
| `/cleaning_system/suction_status` | std_msgs/Bool | 흡입 상태 |

## 주요 서비스

| 서비스 | 타입 | 설명 |
|--------|------|------|
| `/cleaning_system/spray` | std_srvs/SetBool | 분사 제어 |
| `/cleaning_system/suction` | std_srvs/SetBool | 흡입 제어 |

## 다음 단계

1. **YOLO11 통합**: 객체 인식 노드 추가
2. **작업 로직**: 감지→이동→청소 자동화
3. **실제 하드웨어**: Jetson Nano/Xavier 포팅
4. **데이터 수집**: 껌/은행열매 데이터셋 구축

## 문의

패키지 관련 문의사항이 있으시면 이슈를 등록해주세요.
