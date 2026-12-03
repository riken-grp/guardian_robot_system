"""asr_relay_node の変換 (recog/ssl/asr/analyzed -> asr/meta_data) のテスト."""

import json
import math
import os
import sys

import pytest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))

from ssl_asr.asr_relay_node import to_meta_data  # noqa: E402


def analyzed(**kw):
    d = {'person_id': 7, 'text': ' こんにちは ', 'confidence': 0.8,
         'language': 'ja', 'language_probability': 0.99, 'duration': 1.5,
         'azimuth': 0.0, 'distance': 1.0, 'location': [1.0, 0.5, 0.2],
         'location_frame': 'robot_base_link',
         'speech_start_ns': 1_700_000_000_123_456_789, 'speech_end_ns': 0,
         'morph': {'surface': ['こんにちは'], 'base_form': ['こんにちは'],
                   'reading': ['こんにちは'], 'pos': ['感動詞'], 'span': ['こんにちは']}}
    d.update(kw)
    return d


def test_meta_data_fields():
    q = to_meta_data(analyzed(), 12.5)
    assert q['words'] == 'こんにちは'
    assert float(json.loads(q['scores'])) == pytest.approx(0.8)
    assert q['sep_port'] == 9999
    assert (q['instance_id'], q['human_id'], q['person_name']) == (7, 7, '')
    assert (q['x'], q['y'], q['z']) == (1000, 500, 200)
    assert q['duration'] == pytest.approx(1500.0)
    assert (q['timestamp_sec'], q['timestamp_msec']) == (1_700_000_000, 123)
    assert q['recog_time'] == '12.5'
    assert q['juman_words'] == ['こんにちは'] and q['juman_pos'] == ['感動詞']
    # 元の項目も残す
    assert q['text'] == ' こんにちは ' and q['person_id'] == 7 and 'morph' in q


def test_position_from_azimuth_without_location():
    d = analyzed(azimuth=math.pi / 2, distance=2.0)
    del d['location']
    q = to_meta_data(d, 0.0)
    assert (q['x'], q['y']) == (0, 2000)


def test_without_morph_and_custom_port():
    d = analyzed()
    del d['morph']
    q = to_meta_data(d, 0.0, sep_port=1234)
    assert q['sep_port'] == 1234 and q['juman_words'] == []
