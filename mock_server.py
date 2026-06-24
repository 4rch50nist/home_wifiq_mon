import socket
import struct
import time
import secrets

from cryptography.hazmat.primitives.asymmetric.ed25519 import (
    Ed25519PrivateKey,
    Ed25519PublicKey,
)
from cryptography.hazmat.primitives import serialization
from cryptography.exceptions import InvalidSignature


HOST = "0.0.0.0"
PORT = 8080


def recv_exact(conn, size):
    data = b""

    while len(data) < size:
        chunk = conn.recv(size - len(data))

        if not chunk:
            raise RuntimeError("Connection closed")

        data += chunk

    return data


PI_PRIVATE_KEY = Ed25519PrivateKey.generate()
PI_PUBLIC_KEY = PI_PRIVATE_KEY.public_key()

ESP_PUBLIC_KEY_BYTES = bytes([
    0x71, 0xFD, 0x72, 0xEF,
    0xA9, 0xF1, 0x38, 0xDB,
    0x19, 0x5F, 0xCC, 0xA4,
    0x8B, 0x89, 0xE4, 0xAA,
    0xE1, 0x54, 0x76, 0xE6,
    0x01, 0xAD, 0xEE, 0x1C,
    0x83, 0x6A, 0x72, 0x79,
    0x07, 0x51, 0xAF, 0x19
])

ESP_PUBLIC_KEY = Ed25519PublicKey.from_public_bytes(
    ESP_PUBLIC_KEY_BYTES
)

pk = PI_PUBLIC_KEY.public_bytes(
    encoding=serialization.Encoding.Raw,
    format=serialization.PublicFormat.Raw
)

print("\nSERVER_PK:\n")
print(", ".join(f"0x{x:02X}" for x in pk))
print()

server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)

server.bind((HOST, PORT))
server.listen()

print(f"Listening on {HOST}:{PORT}")

while True:

    conn, addr = server.accept()

    print(f"\nClient connected: {addr}")

    try:

        hello = recv_exact(conn, 48)

        device_id = hello[:32].split(b"\0", 1)[0].decode()
        firmware = hello[32:48].split(b"\0", 1)[0].decode()

        print("Device ID :", device_id)
        print("Firmware  :", firmware)

        nonce = secrets.token_bytes(32)
        timestamp = int(time.time())

        challenge_message = (
            nonce +
            struct.pack("<Q", timestamp)
        )

        challenge_signature = PI_PRIVATE_KEY.sign(
            challenge_message
        )

        payload = (
            challenge_message +
            challenge_signature
        )

        print(f"Sending {len(payload)} bytes")

        sent = conn.send(payload)

        print(f"send() returned {sent}")

        response = recv_exact(conn, 96)

        resp_device_id = (
            response[:32]
            .split(b"\0", 1)[0]
            .decode()
        )

        signature = response[32:]

        signed_message = (
            nonce +
            struct.pack("<Q", timestamp) +
            response[:32]
        )

        try:

            ESP_PUBLIC_KEY.verify(
                signature,
                signed_message
            )

            print("ESP AUTHENTICATED")
            print("Response Device:", resp_device_id)

            conn.sendall(bytes([1])); 

        except InvalidSignature:

            print("INVALID ESP SIGNATURE")

            conn.sendall(bytes([0]));

    except Exception as e:

        print("ERROR:", e)

    finally:

        conn.close()
