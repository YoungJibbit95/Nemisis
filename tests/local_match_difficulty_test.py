import argparse
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import local_match

class CliDifficultyTest(unittest.TestCase):
    def test_parser(self):
        for flag in ('-BotDifficulty', '--bot-difficulty'):
            with patch.object(sys, 'argv', ['local_match', flag, 'hard']):
                self.assertEqual(local_match.parse_args().bot_difficulty, 'hard')
        with patch.object(sys, 'argv', ['local_match']):
            self.assertEqual(local_match.parse_args().bot_difficulty, 'normal')

    def test_cli_passes_hard(self):
        opts = argparse.Namespace(bin=None, port=27015, bots=1, action='start', map='outer-facility', mode='duel', team=1, score=10, seconds=180, bot_difficulty='hard')
        with patch.object(local_match, 'LocalMatch') as cls:
            cls.return_value.start.return_value.port = 27015
            self.assertEqual(local_match.run_command(opts), 0)
            self.assertEqual(cls.return_value.start.call_args.kwargs, {'difficulty':'hard'})

    def test_server_arguments_and_default_compatibility(self):
        rules=local_match.Rules('outer-facility','duel',1,1,10,180)
        row=local_match.Listing('a'*32,27015,rules,0,'waiting',180)
        with tempfile.TemporaryDirectory() as home, patch.dict(os.environ, {'LOCALAPPDATA':home,'HOME':home}):
            service=local_match.LocalMatch()
            class Process:
                def poll(self): return None
            args=[]
            def spawn(_exe, argv, out):
                args.append(argv)
                out.write(b'MATCH_LISTEN 27015\n'); out.flush()
                return Process()
            with patch.object(service,'spawn',side_effect=spawn), patch.object(service,'listings',return_value=[row]):
                service.start(rules,0,Path('server.exe'))
                service.start(rules,0,Path('server.exe'),difficulty='hard')
            self.assertNotIn('--bot-difficulty=normal',args[0])
            self.assertIn('--bot-difficulty=hard',args[1])
            self.assertEqual(args[1][0], '--bind=127.0.0.1')
            with self.assertRaises(ValueError): service.start(rules,difficulty='invalid')

if __name__ == '__main__': unittest.main()
