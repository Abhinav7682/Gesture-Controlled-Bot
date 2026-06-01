import cv2
import mediapipe as mp
import socket

ESP32_IP = "10.172.233.32"
UDP_PORT = 8080

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

mp_hands = mp.solutions.hands
hands = mp_hands.Hands(max_num_hands=1, min_detection_confidence=0.7)
mp_draw = mp.solutions.drawing_utils

cap = cv2.VideoCapture(0)

def count_fingers(hand_landmarks):
    """Simple logic to count raised fingers based on landmark y-coordinates."""
    tip_ids = [4, 8, 12, 16, 20]
    fingers = []

    if hand_landmarks.landmark[tip_ids[0]].x < hand_landmarks.landmark[tip_ids[0] - 1].x:
        fingers.append(1)
    else:
        fingers.append(0)

    for i in range(1, 5):
        if hand_landmarks.landmark[tip_ids[i]].y < hand_landmarks.landmark[tip_ids[i] - 2].y:
            fingers.append(1)
        else:
            fingers.append(0)
            
    return fingers.count(1)

print("Starting Camera... Press 'q' to quit.")

while True:
    success, img = cap.read()
    if not success:
        break
        
    img = cv2.flip(img, 1)
    img_rgb = cv2.cvtColor(img, cv2.COLOR_BGR2RGB)
    results = hands.process(img_rgb)

    cmd = "S" 
    status_text = "Stop"

    if results.multi_hand_landmarks:
        for hand_landmarks in results.multi_hand_landmarks:
            mp_draw.draw_landmarks(img, hand_landmarks, mp_hands.HAND_CONNECTIONS)
            
            fingers_up = count_fingers(hand_landmarks)
            
            if fingers_up == 5:
                cmd = "F"
                status_text = "Forward"
            elif fingers_up == 0:
                cmd = "S"
                status_text = "Stop"
            elif fingers_up == 1:
                cmd = "R"
                status_text = "Right"
            elif fingers_up == 2:
                cmd = "L"
                status_text = "Left"
            elif fingers_up == 3:
                cmd = "B"
                status_text = "Backward"

    sock.sendto(cmd.encode(), (ESP32_IP, UDP_PORT))

    cv2.putText(img, f'Command: {status_text}', (20, 50), cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)
    cv2.imshow("Gesture Control Bot", img)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

sock.sendto(b"S", (ESP32_IP, UDP_PORT))
cap.release()
cv2.destroyAllWindows()