import rclpy
from rclpy.node import Node
from example_interfaces.msg import String
from queue import Queue
import espeakng
import threading
import time

class NovelNodeSub(Node):
    def __init__(self, node_name):
        super().__init__(node_name)
        self.get_logger().info(f"{node_name}, start")
        self.novel_queue = Queue()
        self.novel_subscriber = self.create_subscription(String, 'novel', self.novel_callback, 10)
        self.speech_thread = threading.Thread(target=self.speaker_thread)
        self.speech_thread.start()

    def speaker_thread(self):
        speaker = espeakng.Speaker()
        speaker.voice = 'zh'
        while rclpy.ok():
            if self.novel_queue.qsize() > 0:
                text = self.novel_queue.get()
                self.get_logger().info(f'朗读{text}')
                speaker.say(text)
                speaker.wait() #阻塞等待说完
            else:
                time.sleep(1.0)



    def novel_callback(self, msg):
        self.novel_queue.put(msg.data)



def main():
    rclpy.init()
    node = NovelNodeSub("novel_sub")
    rclpy.spin(node)
    rclpy.shutdown()