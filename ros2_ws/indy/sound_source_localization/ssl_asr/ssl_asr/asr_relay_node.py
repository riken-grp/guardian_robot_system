"""ROS2 node that republishes ssl_asr results in the asr/meta_data format.

Subscribes ``in_analyzed`` (recog/ssl/asr/analyzed, the morph_node output)
and publishes ``out_meta_data`` (asr/meta_data) with the fields of the
kad/asr metadata (words, scores, sep_port, x, y, z, instance_id, ...), so
that the nodes that read asr/meta_data receive the ssl_asr results too.
The original ssl_asr fields are kept.  The header is copied.

``sep_port`` is set to the ``sep_port`` parameter (default 9999), which
db_management's register_db_asr_node skips (it registers the ssl_asr results
from recog/ssl/asr/analyzed).
"""

import json
import math

import rclpy
from rclpy.node import Node

from common_msgs.msg import StringStamped

DEFAULT_SEP_PORT = 9999

# morph (morph.analyze) -> juman_* of asr/meta_data
_MORPH_TO_JUMAN = {
    'surface': 'juman_words',
    'base_form': 'juman_genkei',
    'reading': 'juman_yomi',
    'pos': 'juman_pos',
    'span': 'juman_span',
}


def speaker_xyz_mm(d: dict) -> tuple:
    """Speaker position (x forward, y left, z) [mm] from location or azimuth/distance."""
    loc = d.get('location')
    if loc is not None and len(loc) >= 3:
        x, y, z = (float(v) for v in loc[:3])
    else:
        azimuth = float(d.get('azimuth', 0.0))
        distance = float(d.get('distance', 0.0))
        x, y, z = distance * math.cos(azimuth), distance * math.sin(azimuth), 0.0
    return round(x * 1000), round(y * 1000), round(z * 1000)


def to_meta_data(d: dict, stamp_sec: float, sep_port: int = DEFAULT_SEP_PORT) -> dict:
    """Return ``d`` (recog/ssl/asr/analyzed) with the asr/meta_data fields added."""
    q = dict(d)
    text = str(d.get('text', '')).strip()
    person_id = int(d.get('person_id', -1))
    x, y, z = speaker_xyz_mm(d)
    start_ns = int(d.get('speech_start_ns', 0))

    q['words'] = text
    q['scores'] = json.dumps(float(d.get('confidence', 0.0)))
    q['duration'] = float(d.get('duration', 0.0)) * 1000.0  # s -> ms
    q['num_frame'] = -1
    q['should_response'] = True
    q['asr_model'] = 'ssl_asr'
    q['recog_time'] = str(stamp_sec)
    q['sep_port'] = int(sep_port)
    q['timestamp_sec'] = start_ns // 1_000_000_000
    q['timestamp_msec'] = (start_ns // 1_000_000) % 1000
    q['human_id'] = person_id
    q['vad'] = 1
    q['x'], q['y'], q['z'] = x, y, z
    q['power'] = -1
    q['sep_id'] = -1
    q['class_id'] = 0
    q['instance_id'] = person_id
    q['person_name'] = ''
    q['is_facing'] = False

    morph = d.get('morph') or {}
    for src, dst in _MORPH_TO_JUMAN.items():
        q[dst] = list(morph.get(src, []))
    return q


class AsrRelayNode(Node):
    """Republish recog/ssl/asr/analyzed as asr/meta_data."""

    def __init__(self) -> None:
        super().__init__('asr_relay_node')
        self.declare_parameter('sep_port', DEFAULT_SEP_PORT)

        self.sub_analyzed = self.create_subscription(
            StringStamped, 'in_analyzed', self._on_analyzed, 10,
        )
        self.pub_meta = self.create_publisher(StringStamped, 'out_meta_data', 10)
        self.get_logger().info(
            f'AsrRelayNode started (sep_port={self.get_parameter("sep_port").value}).')

    def _on_analyzed(self, msg: StringStamped) -> None:
        try:
            d = json.loads(msg.data)
        except ValueError:
            self.get_logger().warn(f'Invalid ASR result (not JSON): {msg.data}')
            return
        if not str(d.get('text', '')).strip():
            return
        stamp_sec = msg.header.stamp.sec + msg.header.stamp.nanosec * 1e-9
        q = to_meta_data(d, stamp_sec, self.get_parameter('sep_port').value)

        out = StringStamped()
        out.header = msg.header
        out.data = json.dumps(q, ensure_ascii=False)
        self.pub_meta.publish(out)


def main(args=None):
    rclpy.init(args=args)
    node = AsrRelayNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
