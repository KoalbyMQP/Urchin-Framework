import time

import serial
import serial.tools.list_ports
import struct

from typing import Union, Any

from serial import Serial


class ESPSerial(object):
    def __init__(self,Debug: bool = False) -> None:
        '''

        '''
        self.START_MARKER: bytes = b'\x07'  # This is the bell character (\a)
        # LATENCY FIX 3: variable-length frames
        # '\a' | VPID (B) | Stream (c) | Len (H, little-endian) | data[Len] | CRC8
        self.HEADER_FORMAT: str = "<BcH"
        self.HEADER_SIZE: int = struct.calcsize(self.HEADER_FORMAT)
        self.COMS_SIZE: int = 1024  # must match COMS_SIZE in Coms.h

        self.BoardTag: bytes = b'URCHIN'
        self.New: bool = True
        self.Debug: bool = Debug

        port: list[Serial] = self.find_esp32_ports()
        if len(port) == 0:
            raise ConnectionError("API did not find any open ports for Urchin firmware\n Insure ESP32 USB to UART serial number is \"urchin\"")

        self.buss: Serial = serial.Serial(port[0], 115200, timeout=1)

    def find_esp32_ports(self) -> list[str]:
        ports: list[Serial] = serial.tools.list_ports.comports()
        esp32_ports = []

        for port in ports:
            if (self.WhoaAreYou(port.device)):
                print(f"Found ESP32 port: {port.device}")
                esp32_ports.append(port.device)

        if len(esp32_ports) == 0:
            return []

        return esp32_ports



    def receive_packet(self):
        return self.receive_packet_internal(self.buss)

    def receive_packet_internal(self, bus: Serial) -> bytes:
        # Wait until the start marker is found
        if not self.find_start_marker_internal(bus):
            if self.New and self.Debug:
                print("Timeout while waiting for start marker (bell character).")
            self.New = False
            return None

        self.New = True

        # LATENCY FIX 3: read header, then exactly Len data bytes + CRC
        header = bus.read(self.HEADER_SIZE)
        if len(header) < self.HEADER_SIZE:
            print(f"Incomplete header received ({len(header)} bytes)")
            return None

        _, _, length = struct.unpack(self.HEADER_FORMAT, header)
        if length > self.COMS_SIZE:
            print(f"Bad frame length {length}, resyncing")
            return None

        body = bus.read(length + 1)  # data + CRC
        if len(body) < length + 1:
            print(f"Incomplete packet received ({len(body)} bytes), expecting {length + 1}.")
            return None

        data, crc = body[:length], body[length]
        if self._crc8(header + data) != crc:
            print("CRC mismatch, dropping frame")
            return None

        return header + data

    @staticmethod
    def _crc8(data: bytes) -> int:
        # CRC-8, poly 0x07, init 0x00 — must match Crc8() in Coms.c
        crc = 0
        for byte in data:
            crc ^= byte
            for _ in range(8):
                crc = ((crc << 1) ^ 0x07) & 0xFF if crc & 0x80 else (crc << 1) & 0xFF
        return crc

    def find_start_marker(self) -> bool:
        return self.find_start_marker_internal(self.buss)

    def find_start_marker_internal(self, bus: Serial) -> bool:
        while True:
            byte = bus.read(1)
            if not byte:
                # Timeout occurred
                return False
            if byte == self.START_MARKER:
                # Marker found
                return True

    def send_packet(self, VPID: int, buff: bytes) -> None:
        self.send_packet_internal(VPID, buff, self.buss)

    def send_packet_internal(self, VPID: int, buff: bytes, bus: Serial) -> None:
        if not (0 <= VPID <= 255):
            raise ValueError("VPID must be an integer between 0 and 255")

        # LATENCY FIX 3: send only the bytes used, plus length and CRC
        buff = buff[:self.COMS_SIZE]
        #print("Sending: |"+str(buff)+"|")
        try:
            header = struct.pack(self.HEADER_FORMAT, VPID, b'N', len(buff))
            bus.write(self.START_MARKER + header + buff + bytes([self._crc8(header + buff)]))

        except Exception as e:
            print("Error while packing or sending:", e)

    def read_packet(self)-> Union[dict[str,Any], None]:
        return self.read_packet_internal(self.buss)

    def read_packet_internal(self, bus: Serial) -> Union[dict[str,Any], None]:
        packet: bytes = self.receive_packet_internal(bus)

        if packet is None:
            return None

        try:
            VPID, Stream, _ = struct.unpack(self.HEADER_FORMAT, packet[:self.HEADER_SIZE])
            # Pad to COMS_SIZE so callers see the same 1024-byte data as before
            data = packet[self.HEADER_SIZE:].ljust(self.COMS_SIZE, b'\x00')

            # Convert list[int] → bytes


            if self.Debug:
                decoded = data.decode("utf-8", errors="ignore").rstrip("\x00")
                print(f"VPID: {VPID}, Stream: {Stream}, Data: {decoded}")

            return {
                "VPID": VPID,
                "Stream": Stream,
                "data": data,
            }

        except struct.error:
            print("Failed to unpack packet.")
        except UnicodeDecodeError:
            print(f"UnicodeDecodeError, raw data: {repr(data)}")

        return None

    def close(self) -> None:
        self.buss.close()

    def WhoaAreYou(self, COM: str) -> bool:
        print("checking a com port")
        VPID: int = 0

        try:
            #Open COM connection
            bus = serial.Serial(
                COM,
                115200,
                timeout=1,
                dsrdtr=False,
                rtscts=False
            )

            time.sleep(0.5)  # give CP2102 + MCU time to settle

            # flush any garbage from boot/reset
            bus.reset_input_buffer()
            bus.reset_output_buffer()

            message = b'Validate'

            if self.Debug:
                print("sending Validate")

            # retry a few times (devices often miss first packet after connect)
            for _ in range(3):
                self.send_packet_internal(VPID, message, bus)

                output = self.CheckForValidate(bus)
                if output:
                    return True

                time.sleep(0.2)

            return False

        except serial.SerialException as e:
            if self.Debug:
                print(f"Serial error on {COM}: {e}")
            return False

        finally:
            try:
                bus.close()
            except:
                pass


    def CheckForValidate(self, bus) -> bool:
        packet = self.read_packet_internal(bus)
        if packet is None:
            return False
        if self.Debug:
            print("VPID:"+str(packet["VPID"]))
            print("Stream:" + str(packet["Stream"]))
            print("data:" + str(packet["data"]))
        if (packet["VPID"] == 0 and packet["Stream"] in (b'D', b'E') and packet["data"].startswith(self.BoardTag) ):
            return True
        return False
