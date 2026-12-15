#!/usr/bin/env python3
"""World of Stronkie 2 - Chapter Two: The Star Shard.
Writes Content/StronkieData/Story/chapter2.json for the Stronkie Kit adventure engine.
Carries over from Chapter One: promise A/B (choice_help / choice_stay), rubber chicken, little sky crystal,
pocket watch, all story flags and tributes. Saves for Chapter Three: c2_chicken_kept / c2_chicken_given,
c2_floppy_returned / c2_floppy_kept.
TRIBUTES are optional easter eggs - never needed.
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import json, os, re, copy
import make_chapter1 as ch1

ROOT = ch1.ROOT
OUT = os.path.join(ROOT, 'Content', 'StronkieData', 'Story', 'chapter2.json')
say, P, rule, pickup = ch1.say, ch1.P, ch1.rule, ch1.pickup

# ------------------------------------------------------------------ items: Chapter One's + new ones
items = copy.deepcopy(ch1.items)
for k in ('bucket_water', 'sky_crystal'):
    items[k].pop('combine', None)
items.update({
    'moon_cake': {'name': 'Slice of Moon Cake', 'icon': 'WoS2/items/moon_cake.png', 'look': 'A free slice of moon cake from Gobbo. FREE. From Gobbo. Somebody write this day down.'},
    'festival_bunting': {'name': 'Festival Bunting', 'icon': 'WoS2/items/festival_bunting.png', 'look': 'A long string of festival bunting. Colourful, light, strong. Like a sail, if you squint.'},
    'telescope_lens': {'name': 'Telescope Lens', 'icon': 'WoS2/items/telescope_lens.png', 'look': 'A big brass telescope lens. A little warm from a sleeping beast\'s cheek.'},
    'sacred_floppy': {'name': 'Sacred Floppy', 'icon': 'WoS2/items/sacred_floppy.png', 'look': 'The Sacred Floppy of the Old Ones. The label says: STAR CHART. 880 KB of pure mystery.'},
    'star_coordinates': {'name': 'Star Coordinates', 'icon': 'WoS2/items/star_coordinates.png', 'look': 'The printout, after 11 minutes: three numbers. 13 ... 31 ... 85.'},
})
items['rubber_chicken']['look'] = 'My rubber chicken with a pulley. It has seen things. It has ridden a zip line.'

# ------------------------------------------------------------------ hotspots
# from Chapter One: the village, library, workshop, garden and meadow tributes and doors stay
KEEP = ['ship_plate', 'mushroom', 'purple_tree', 'kickstart_disk', 'monolith_coupon', 'notice_board', 'fountain_tribute',
        'elder_door', 'workshop_door', 'monkey_painting', 'zork_book', 'brass_lamp', 'games_shelf', 'library_exit',
        'block_crates', 'kickstart_shelf', 'guru_tablet', 'competition_pro', 'rc_car', 'workshop_exit',
        'garden_gate', 'sierra_sign', 'standing_stone', 'clover']
hotspots = [copy.deepcopy(h) for h in ch1.hotspots if h['id'] in KEEP]

hotspots += [
    # ---- village, morning
    {'id': 'starraven', 'name': 'STARRAVEN', 'radius': 260, 'click': 260,
     'look': 'The STARRAVEN. NOVA says she is "resting her thrusters". She is sulking because we are taking a glider.'},
    {'id': 'gtg_poster', 'name': 'Grand Theft Glider VI Poster', 'tribute': 'gtg6_delayed', 'tribute_name': 'Grand Theft Glider VI - DELAYED',
     'look': [rule(do=[P('GRAND THEFT GLIDER VI ... DELAYED.'), P('"Steal the sky... later." Of course. Of COURSE it is delayed.')])]},
    {'id': 'well', 'name': 'Old Well', 'radius': 220, 'look': 'The Old Well. After yesterday, I have a lot of respect for this well.'},
    {'id': 'gobbo_stall', 'name': 'Gobbo\'s Stall', 'radius': 240, 'look': 'Gobbo\'s stall. Today there is a new sign: FESTIVAL LEFTOVERS - ASK GOBBO.'},
    {'id': 'moonflower', 'name': 'Great Moonflower', 'radius': 300, 'stand': 'moonflower_stand',
     'look': 'The Great Moonflower is still open, glowing softly in the morning light.'},
    {'id': 'bunting_high', 'name': 'Festival Bunting', 'if': ['!c2_got_bunting'], 'radius': 300, 'click': 160,
     'look': 'Festival bunting, way up high between two poles. Colourful, light, strong...',
     'use': 'Way too high for me. Somebody small, light and full of energy could climb up there.'},
    {'id': 'tower', 'name': 'Lookout Tower', 'radius': 260,
     'look': 'The Lookout Tower. From up there you can see all the way to the Crystal Mountains.',
     'use': [['travel', 'tower_top']]},
    {'id': 'tower_down', 'name': 'Stairs Down', 'radius': 160, 'look': 'The way back down.', 'use': [['travel', 'tower_base']]},
    {'id': 'kickstart_junk', 'name': 'Disks in the Junk', 'tribute': 'kickstart_junk', 'tribute_name': 'Amiga Kickstart 1.3, 2.0 and 3.1 in Bix\'s junk',
     'look': [rule(do=[P('Three disks in Bix\'s junk: Kickstart 1.3, 2.0 and 3.1.'), P('The whole history of a little computer that could. Bix uses them as coasters. Again.')])]},
    # ---- Snowy Ledge
    {'id': 'vex_tent', 'name': 'Old Tent', 'tribute': 'vex_tent', 'tribute_name': 'Vex\'s old tent on the ledge',
     'look': [rule(do=[P('Vex\'s old tent. Still smells of evil plans and burnt toast.'), P('Inside: one sock, a very dramatic cape, and a "World Domination for Dummies".')])],
     'use': 'I am not going in there. The cape might still be warm.'},
    {'id': 'for_sale', 'name': 'FOR SALE Sign', 'tribute': 'for_sale', 'tribute_name': 'Vex\'s tent: FOR SALE, slightly evil',
     'look': '"FOR SALE. Slightly evil. No refunds." Gobbo has clearly been up here.'},
    {'id': 'do_not_shout', 'name': 'Sign', 'look': [rule(do=[P('"DO NOT SHOUT! (avalanches) - Bix"'), P('...I really, really want to shout now.')])]},
    {'id': 'footprints', 'name': 'Huge Footprints', 'look': 'Huge footprints in the snow, going to the cave. Something BIG lives up here. Something that likes caves.'},
    # ---- Ice Cave
    {'id': 'beast_lens', 'name': 'Telescope Lens', 'if': ['!c2_got_lens'], 'radius': 180, 'stand': 'beast_stand',
     'look': [rule(cond=['c2_beast_moved'], line='The lens is free now. Quietly...'),
              rule(line='A big brass telescope lens. And on top of it: the beast\'s head. Snoring.')],
     'use': [rule(cond=['c2_beast_moved'], do=[P('Very... very... quietly...'), ['give', 'telescope_lens'], ['set', 'c2_got_lens'], ['medal', 'c2_lens'],
                                                 P('Got it! The telescope lens of the Old Ones.')]),
             rule(line='Its head is right on top of it. I need it to lift its head... or to sleep very, very deeply.')],
     'items': {'rubber_chicken': [rule(do=[['dialogue', 'c2_chicken']])]}},
    {'id': 'red_cap', 'name': 'Frozen Cap', 'tribute': 'red_cap', 'tribute_name': 'A red cap frozen in the ice',
     'look': [rule(do=[P('A red cap, frozen in the ice. Somebody jumped very high, very often, and landed very wrong.'), P('Let\'s-a not go there.')])],
     'use': 'It\'s stuck fast. Whoever owned it will have to grow a new hat. Or find a mushroom.'},
    {'id': 'skier_tracks', 'name': 'Tracks in the Snow', 'tribute': 'skier_tracks', 'tribute_name': 'Footprints chasing a skier',
     'look': [rule(do=[P('Two ski tracks... and huge footprints right behind them, getting closer and closer.'), P('Somewhere a skier is still pressing F to go faster.')])]},
    # ---- Sky Temple
    {'id': 'temple_gate', 'name': 'Crystal Gate', 'if': ['!c2_gate_open'], 'radius': 320, 'stand': 'gate_stand',
     'look': 'A gate of pure crystal. In the middle: a hollow, shaped like a star. Like a certain shard.',
     'use': [rule(do=[['dialogue', 'c2_gate']])]},
    {'id': 'hero_glasses', 'name': 'Groucho Glasses', 'tribute': 'hall_of_hero', 'tribute_name': 'The Hall of the Hero (Part One\'s relics)',
     'look': 'My Groucho glasses! The perfect disguise. Nobody ever recognised me. Except everybody.',
     'use': [rule(do=[say('Quill', 'DO NOT TOUCH THE EXHIBITS!')])]},
    {'id': 'hero_kite', 'name': 'Pip\'s Kite', 'tribute': 'hall_of_hero', 'look': 'Pip\'s kite! He cried for a week when it went into the museum. Then he got cake.',
     'use': [rule(do=[say('Quill', 'DO NOT TOUCH THE EXHIBITS!')])]},
    {'id': 'hero_plug', 'name': 'A Plug', 'tribute': 'hall_of_hero', 'look': 'The plug of Vex\'s machine. The most important plug in history. I pulled it. Very heroically.',
     'use': [rule(do=[say('Quill', 'DO NOT TOUCH THE EXHIBITS! Especially not the plug. People get ideas.')])]},
    {'id': 'hero_fragments', 'name': 'Star Fragments', 'tribute': 'hall_of_hero', 'look': 'All 16 star fragments, glowing on their cushion. Collecting them took me one whole adventure.',
     'use': [rule(do=[say('Quill', 'DO NOT TOUCH THE EXHIBITS! I counted them. Twice.')])]},
    {'id': 'hero_portrait', 'name': 'Portrait', 'tribute': 'hall_of_hero', 'look': 'A portrait of Sir Edmund. He looks like he is about to say something about protocol.'},
    {'id': 'hero_bucket', 'name': 'Bucket', 'tribute': 'rogers_bucket', 'tribute_name': 'Space Quest: Roger\'s bucket, ON LOAN',
     'look': [rule(do=[P('A mop bucket. The sign says: ON LOAN from a janitor named Roger.'), P('He wants it back. He has been asking. Every day. By mail. From space.')])]},
    {'id': 'hero_sandwich', 'name': 'Sandwich', 'tribute': 'hall_of_hero', 'look': 'My half-eaten sandwich from Part One. They put it in a MUSEUM. It\'s not my best side.',
     'use': [rule(do=[P('I\'m a bit hungry, actually...'), say('Quill', 'DO! NOT! TOUCH! THE! EXHIBITS!')])]},
    {'id': 'city_model', 'name': 'City Model', 'tribute': 'city_model', 'tribute_name': 'The museum in the city in the museum...',
     'look': [rule(do=[P('A tiny model of the city. With a tiny museum in it. With a tiny model of the city inside...'), P('...with a tinier museum, with a tinier model... I need to sit down.')])]},
    {'id': 'ghost_poster', 'name': 'Poster', 'tribute': 'ghost_zappers', 'tribute_name': 'Ghost Zappers poster',
     'look': 'GHOST ZAPPERS - "Who you gonna zap?" Even the Old Ones had good taste in games.'},
    {'id': 'amiga', 'name': 'Amiga 500', 'tribute': 'lab_computers', 'tribute_name': 'The four computers of the First Age',
     'look': 'An Amiga 500! Insert disk. The little hand. The finest computer of the First Age.',
     'use': 'It needs a disk.',
     'items': {'sacred_floppy': [rule(cond=['!c2_printed'], do=[P('*clunk* ... *grind* ... *grind grind* ... It\'s reading the Sacred Floppy!'),
                                                                   ['card', 'WoS2/cards/lab.jpg', '11 minutes later ...'],
                                                                   P('The printer wakes up. ZZZZZT ... ZZT ... ZZZZZZZZT.'), ['give', 'star_coordinates'], ['set', 'c2_printed'],
                                                                   ['medal', 'c2_printed'], P('Coordinates of a star: 13 ... 31 ... 85.')]),
                                 rule(line='I already have the printout. The Amiga is humming happily.')]}},
    {'id': 'c64', 'name': 'Commodore 64', 'tribute': 'c64_disk', 'tribute_name': 'C64: wants a 5.25 inch disk',
     'look': '**** COMMODORE 64 ****  READY.',
     'items': {'sacred_floppy': 'The C64 wants a 5.25 inch disk. This one is 3.5 inch. The C64 sulks. LOAD "*",8,1 - FILE NOT FOUND.'}},
    {'id': 'atari', 'name': 'Atari ST', 'tribute': 'atari_format', 'tribute_name': 'Atari ST: FORMAT DISK?',
     'look': 'An Atari ST with its GEM desktop. A worthy rival.',
     'items': {'sacred_floppy': [rule(do=[P('The Atari ST asks: FORMAT DISK?'), P('NO! No no no no. Eject, eject!')])]}},
    {'id': 'dos_pc', 'name': 'DOS PC', 'tribute': 'abort_retry_fail', 'tribute_name': 'DOS PC: Abort, Retry, Fail?',
     'look': 'A beige DOS PC. C:\\> and a blinking cursor. That\'s it. That\'s the whole show.',
     'items': {'sacred_floppy': [rule(do=[P('Not ready reading drive A. Abort, Retry, Fail?'), P('...Fail. Definitely fail.')])]}},
    {'id': 'astro_chicken', 'name': 'Arcade Machine', 'tribute': 'astro_chicken', 'tribute_name': 'Space Quest: ASTRO CHICKEN high score',
     'look': [rule(do=[P('ASTRO CHICKEN! High score: 1. ROGER 999990.'), P('2. PILOT 40. ...I was having an off day.')])],
     'use': 'No coins. Gobbo has all the coins in the universe.'},
    {'id': 'printer', 'name': 'Printer', 'look': [rule(cond=['c2_printed'], line='The printer is resting after the hardest 11 minutes of its life.'),
                                                   rule(line='A printer of the First Age. It looks slow. Very, very slow.')]},
    {'id': 'telescope', 'name': 'Great Telescope', 'radius': 320, 'stand': 'telescope_stand',
     'look': [rule(cond=['c2_lens_in'], line='The great telescope of the Old Ones, with its lens back in.'),
              rule(line='The great telescope of the Old Ones. Its lens is missing.')],
     'use': [rule(cond=['!c2_lens_in'], line='There\'s no lens in it. Somewhere, somebody is sleeping on it.'),
             rule(cond=['!c2_printed'], line='I need to know WHERE to look. Some coordinates of a star...'),
             rule(do=[['dialogue', 'c2_wheel']])],
     'items': {'telescope_lens': [rule(do=[P('The lens clicks into place. Perfect fit.'), ['take', 'telescope_lens'], ['set', 'c2_lens_in']])],
               'star_coordinates': [rule(cond=['c2_lens_in'], do=[['dialogue', 'c2_wheel']]), rule(line='First the lens.')]}},
    {'id': 'scope_wheel', 'name': 'Wheel', 'radius': 200,
     'look': 'A big brass wheel with numbers all around it, from 0 to 99.',
     'use': [rule(cond=['c2_lens_in', 'c2_printed'], do=[['dialogue', 'c2_wheel']]), rule(line='It turns the telescope. But I need the lens in, and the numbers.')]},
    {'id': 'star_chart', 'name': 'Star Chart', 'look': 'A star chart of the Old Ones. One star is circled again and again.'},
]

# ------------------------------------------------------------------ characters
jacket = [0.9, 0.38, 0.06]
characters = copy.deepcopy({k: ch1.characters[k] for k in ('pip', 'lyra', 'zooma', 'bix', 'gobbo', 'gnome')})
characters['pip']['places'] = [{'if': ['c2_pip_climbing'], 'spot': 'pip_bunting_top'}, {'if': ['!c2_got_bunting'], 'spot': 'pip_bunting'}, {'spot': 'pip_square'}]
characters['pip']['talk'] = [['dialogue', 'c2_pip']]
characters['pip']['items'] = {'moon_cake': [rule(do=[['dialogue', 'c2_pip', 'cake']])], '*': [rule(do=[say('Pip', 'Is it cake? It\'s not cake. Awww.')])]}
characters['lyra']['colors'] = [[0.2, 0.35, 0.85], [0.82, 0.84, 0.9]]   # long blue dress, silver hair
characters['lyra']['look'] = [rule(cond=['c2_jacket'], line='Lyra, in my flight jacket. It\'s a bit big on her. It\'s perfect.'),
                              rule(line='Lyra. Long silver hair, a long blue dress, and the star shard on its string, glowing brighter than ever.')]
characters['lyra']['places'] = [{'if': ['c2_gate_open'], 'spot': 'lyra_obs'}, {'if': ['c2_got_lens'], 'spot': 'lyra_gate'},
                                {'if': ['c2_jacket'], 'spot': 'lyra_cave'}, {'if': ['c2_flown'], 'spot': 'lyra_ledge'}, {'spot': 'lyra_square2'}]
characters['lyra']['talk'] = [['dialogue', 'c2_lyra']]
characters['lyra']['items'] = {'telescope_lens': [rule(do=[say('Lyra', 'The lens! Now the telescope... it\'s in the temple, at the very top.')])],
                               'rubber_chicken': [rule(do=[say('Lyra', 'He\'s cute. In a rubbery way.')])]}
characters['zooma']['places'] = [{'if': ['!c2_flown'], 'spot': 'zooma_square'}, {'spot': 'zooma_spot'}]
characters['zooma']['talk'] = [['dialogue', 'c2_zooma']]
characters['bix']['places'] = [{'if': ['!c2_flown'], 'spot': 'bix_tower'}, {'spot': 'bix_spot'}]
characters['bix']['talk'] = [['dialogue', 'c2_bix']]
characters['bix']['items'] = {'festival_bunting': [rule(do=[['dialogue', 'c2_bix', 'sail']])]}
characters['gobbo']['talk'] = [['dialogue', 'c2_gobbo']]
characters['gobbo']['items'] = {'*': [rule(do=[say('Gobbo', 'Hee hee! Gobbo doesn\'t buy, Gobbo sells! NO REFUNDS!')])]}
characters['gnome']['talk'] = [['dialogue', 'c2_gnome']]
characters.update({
    'quill': {'name': 'Quill', 'type': 'plush',
              'plush': {'height': 90, 'body': [0.08, 0.12, 0.42], 'belly': [0.62, 0.66, 0.72], 'ears': 2, 'ear_inner': [0.75, 0.55, 0.5],
                        'glasses': True, 'glasses_color': [0.9, 0.7, 0.15], 'satchel': True},
              'places': [{'spot': 'quill_spot'}],
              'look': 'Quill, Keeper of the Museum of the Old Ones. Dark blue, thick glasses, a satchel full of index cards. Very strict about exhibits.',
              'talk': [['dialogue', 'c2_quill']],
              'items': {'sacred_floppy': [rule(cond=['c2_printed'], do=[['dialogue', 'c2_quill', 'give_back']]),
                                          rule(do=[say('Quill', 'Give it back? You haven\'t even USED it yet!')])],
                        '*': [rule(do=[say('Quill', 'Is that for the museum? It needs a label first. And a form. In triplicate.')])]}},
    'beast': {'name': 'Big White Beast', 'type': 'plush', 'radius': 360, 'click': 220,
              'plush': {'height': 380, 'beast': True, 'body': [0.92, 0.93, 0.96], 'belly': [0.8, 0.83, 0.9]},
              'places': [{'spot': 'beast_spot'}],
              'look': [rule(cond=['c2_beast_moved'], line='The big white beast from Part One, fast asleep and very happy. Its head is off the lens now.'),
                       rule(line='The big white beast from Part One! Fast asleep... with its head on the telescope lens.')],
              'talk': 'Shhh. I am NOT waking that up.',
              'items': {'rubber_chicken': [rule(cond=['!c2_beast_moved'], do=[['dialogue', 'c2_chicken']]), rule(line='It\'s already asleep and happy.')],
                        '*': 'It snores at that. Loudly.'}},
    'glider_nosail': {'name': 'Glider Mark Two', 'type': 'plush', 'radius': 420, 'click': 260,
                      'plush': {'glider': True, 'sail': False},
                      'places': [{'if': ['!c2_sail'], 'spot': 'tower_glider'}],
                      'look': 'The Glider Mark Two! Bigger wings! Room for two! A cup holder! ...No sail.',
                      'talk': 'Without a sail it\'s a very nice bench.',
                      'items': {'festival_bunting': [rule(do=[['dialogue', 'c2_bix', 'sail']])]}},
    'glider': {'name': 'Glider Mark Two', 'type': 'plush', 'radius': 420, 'click': 260,
               'plush': {'glider': True, 'sail': True},
               'places': [{'if': ['c2_flown'], 'spot': 'ledge_sledge'}, {'if': ['c2_sail'], 'spot': 'tower_glider'}],
               'look': [rule(cond=['c2_flown'], line='The Glider Mark Two. Since the landing, a very good sledge.'),
                        rule(line='The Glider Mark Two, with a sail of festival bunting. Ready to fly.')],
               'talk': [rule(cond=['c2_flown'], line='It\'s a sledge now. A proud sledge.'), rule(do=[['dialogue', 'c2_flight']])]},
})

# ------------------------------------------------------------------ dialogues
D = {
    'c2_pip': {
        'start': {'goto': [{'if': ['c2_got_bunting'], 'node': 'after'}],
                  'do': [say('Pip', 'Bix says his glider needs a sail! Something colourful. Like that festival bunting up there!'),
                         say('Pip', 'I could climb up and get it... if I had energy. CAKE energy.')]},
        'after': {'do': [say('Pip', 'Fly safe! And if you see cake in the mountains, bring me some!')]},
        'cake': {'do': [['take', 'moon_cake'], say('Pip', 'CAKE! MOON CAKE! For me? You are the best pilot in the universe!'),
                        P('Could you get that bunting down for me? The one way up there.'), say('Pip', 'Easy peasy, cake squeezy!'),
                        ['glow', 'pip', '1'], ['set', 'c2_pip_climbing'], ['wait', '1.4'], say('Pip', 'Got it! Catch!'),
                        ['give', 'festival_bunting'], ['set', 'c2_got_bunting'], ['unset', 'c2_pip_climbing'], ['medal', 'c2_bunting']]}},
    'c2_lyra': {
        'start': {'goto': [{'if': ['c2_message'], 'node': 'end_start'}, {'if': ['c2_flown', '!c2_jacket'], 'node': 'cold'},
                           {'if': ['c2_jacket', '!c2_beast_moved'], 'node': 'cave'}, {'if': ['c2_flown'], 'node': 'onward'}],
                  'do': [say('Lyra', 'Pilot! Look at my shard! It started glowing at dawn, and it won\'t stop.')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'About last night...', 'once': True, 'do': [say('Lyra', 'About last night... You only stood on my feet four times.'),
                                                              P('Five. I didn\'t mention the one during the slow song.'), say('Lyra', 'I noticed. I didn\'t mind.')], 'next': 'hub'},
            {'text': 'Where does the shard point?', 'do': [say('Lyra', 'Up there. The Crystal Mountains. Elder Zooma says the Old Ones built an observatory at the top of the Sky Temple.')], 'next': 'hub'},
            {'text': 'Let\'s find a way up there.', 'do': [say('Lyra', 'The path is snowed in. But Bix has been building something all year at the Lookout Tower...')]}]},
        'cold': {'do': [say('Lyra', 'Brrr. It\'s f-f-freezing up here.')],
                 'choices': [{'text': 'Here, take my flight jacket.', 'do': [['set', 'c2_jacket'], ['medal', 'c2_jacket'], P('It\'s a bit big on you.'),
                                                                             say('Lyra', 'It\'s perfect.'), say('Lyra', 'The shard points to that cave... and past it, the temple.')]},
                             {'text': 'Let\'s keep moving, it\'ll warm us up.', 'do': [say('Lyra', 'You go ahead, hero. I\'ll be here. Turning into an ice cube.')]}]},
        'cave': {'do': [say('Lyra', 'Look at it... it\'s like a giant, fluffy pillow. Sleeping on our lens.')],
                 'choices': [{'text': 'Lyra... could you sing to it? The Moon Dance song?', 'do': [['dialogue', 'c2_sing']]},
                             {'text': 'I\'ll think of something.', 'do': []}]},
        'onward': {'do': [say('Lyra', 'The temple, pilot. The shard is pulling me there. I can feel it.')]},
        'end_start': {'goto': [{'if': ['chapter2_done'], 'node': 'after_end'}],
                      'do': [say('Lyra', 'Pilot... last night, under the two moons, you made me a promise.')],
                      'next': 'promise'},
        'promise': {'goto': [{'if': ['choice_stay'], 'node': 'promise_b'}, {'node': 'promise_a'}]},
        'promise_a': {'do': [say('Lyra', 'You said you\'d help me find them. Whoever they are. Wherever they are. Did you mean it?'),
                             P('Every word. Then we\'ll find that Red Door. Together.')], 'next': 'kiss'},
        'promise_b': {'do': [say('Lyra', 'You said you\'d stay here with me, on Stronkie. But now... I\'m the one who wants to leave.'),
                             P('Then I\'ll stay with you wherever you go. That still counts.')], 'next': 'kiss'},
        'kiss': {'do': [['glow', 'pip', '1'], say('Lyra', '*a quick kiss on the cheek*'),
                        P('I really need to get proper Stronkie ears. Then at least they\'d glow.')], 'next': 'floppy'},
        'floppy': {'goto': [{'if': ['has:sacred_floppy'], 'node': 'kept'}, {'node': 'fin'}]},
        'kept': {'do': [['set', 'c2_floppy_kept']], 'next': 'fin'},
        'fin': {'do': [['set', 'chapter2_done'], ['medal', 'c2_end'],
                       ['end', 'End of Chapter Two.\n\nTo be continued in Chapter Three: The Red Door.', '3']]},
        'after_end': {'do': [say('Lyra', 'The Red Door, pilot. Under the temple. Soon.')]}},
    'c2_sing': {
        'start': {'do': [say('Lyra', 'Sing? Here? ...All right. For the lens.'), ['music', 'moondance.mod'],
                         say('Lyra', '"Two moons rising, one heart beating, dance until the stars go home..."'),
                         P('The beast sighs... and rolls over into an even deeper sleep. Its head slides off the lens!'),
                         ['set', 'c2_beast_moved'], ['set', 'c2_chicken_kept'], ['unset', 'c2_chicken_given'], ['medal', 'c2_beast'],
                         P('That was beautiful. And I still have my chicken.'), ['music', 'cave.mod']]}},
    'c2_chicken': {
        'start': {'do': [P('Here, big fellow. Something soft to cuddle.'), ['take', 'rubber_chicken'],
                         P('The beast grabs the chicken, hugs it tight and lifts its head... right off the lens!'),
                         P('Goodbye, chicken. You were the bravest of us all.'),
                         ['set', 'c2_beast_moved'], ['set', 'c2_chicken_given'], ['unset', 'c2_chicken_kept'], ['medal', 'c2_beast']]}},
    'c2_gate': {
        'start': {'do': [P('A star-shaped hollow... Lyra! Your shard. It\'s the same shape.'),
                         say('Lyra', 'Let me try...'), ['sfx', 'medal'], ['set', 'c2_gate_open'], ['medal', 'c2_gate'],
                         say('Lyra', 'It opened for me. Pilot, it KNEW me!')]}},
    'c2_flight': {
        'start': {'do': [P('Right. Mountains. Hold on to your cup, here we go...'),
                         say('Lyra', 'Were you going to fly off without me? It\'s MY shard, pilot. Where it goes, I go. Move over.'),
                         P('Yes, ma\'am.'), say('Bix', 'Cup holder is on the left! Good luck!'),
                         ['music', 'mountain.mod'], ['set', 'c2_flying'], ['fly', 'ledge_land', '16', '9000', 'lyra', 'glider'],
                         ['unset', 'c2_flying'], ['set', 'c2_flown'], ['night'], ['medal', 'c2_flight'],
                         P('*THUMP* ... Firm landing.'), say('Lyra', 'That was a landing?'),
                         P('Any landing you can walk away from. And look - the glider is a sledge now.'),
                         say('Lyra', 'Brrr. It\'s freezing up here...')]}},
    'c2_zooma': {
        'start': {'do': [say('Elder Zooma', 'Ah, the shard. Up in the Crystal Mountains the Old Ones built an observatory, at the top of the Sky Temple.'),
                         say('Elder Zooma', 'Perhaps the shard wants Lyra to look at the stars too.')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'How do we get up there?', 'do': [say('Elder Zooma', 'The path is snowed in. But Bix has spent the whole year building the Glider Mark Two. It only needs a sail.')], 'next': 'hub'},
            {'text': 'What are the Old Ones?', 'once': True, 'do': [say('Elder Zooma', 'The ones who were here before us. They built in crystal and stone, and they loved the stars... and, for some reason, small beige computers.')], 'next': 'hub'},
            {'text': 'Thanks, Elder.', 'do': []}]}},
    'c2_bix': {
        'start': {'goto': [{'if': ['c2_sail'], 'node': 'ready'}],
                  'do': [say('Bix', 'The Glider Mark Two! Bigger wings! Room for two! A cup holder!')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'Does it fly?', 'do': [say('Bix', 'It WILL fly. It only needs a sail. Something colourful, light and strong. I used all my cloth on the cup holder.')], 'next': 'hub'},
            {'text': 'Why a cup holder?', 'once': True, 'do': [say('Bix', 'Priorities, pilot. Priorities.')], 'next': 'hub'},
            {'text': 'I\'ll find you a sail.', 'do': []}]},
        'sail': {'do': [['take', 'festival_bunting'], say('Bix', 'Festival bunting! Colourful AND aerodynamic! Hold still, glider...'),
                        ['set', 'c2_sail'], ['medal', 'c2_sail'], say('Bix', 'She\'s ready! Point her at the mountains and hold on to your cup.')]},
        'ready': {'do': [say('Bix', 'She\'s ready! Climb in, pilot!')]}},
    'c2_gobbo': {
        'start': {'do': [say('Gobbo', 'Hee hee! Morning! Festival leftovers! Everything must go!')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'Any moon cake left?', 'if': ['!c2_cake'], 'do': [
                say('Gobbo', 'Hee hee! For the hero of the Moon Dance: a free slice of moon cake! FREE!'), ['give', 'moon_cake'], ['set', 'c2_cake'],
                say('Gobbo', 'Don\'t tell anyone Gobbo gave something away. Gobbo has a reputation.')], 'next': 'hub'},
            {'text': 'Have you been up to the mountains?', 'once': True, 'do': [
                say('Gobbo', 'Gobbo sold a tent up there once. Slightly evil. NO REFUNDS. Hee hee!'), ['tribute', 'gobbo_tent', 'Gobbo sold Vex\'s tent']], 'next': 'hub'},
            {'text': 'Bye, Gobbo.', 'do': []}]}},
    'c2_quill': {
        'start': {'goto': [{'if': ['c2_quill_ok'], 'node': 'friend'}],
                  'do': [say('Quill', 'Halt! Do not touch the exhibits! Welcome to the Museum of the Old Ones. I am Quill, Keeper of the Museum.')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'What is this hall?', 'once': True, 'do': [say('Quill', 'The Hall of the Hero! Every relic of the Hero of Stronkie. Catalogued, labelled, dusted. Twice a day.')], 'next': 'hub'},
            {'text': 'I\'m the Hero of Stronkie, actually.', 'do': [
                say('Quill', 'Ha! A man in a black coat said exactly the same thing last week. He tried to take the Sacred Floppy!'),
                say('Quill', 'If you are the real Hero, answer three questions that only the real Hero knows.')], 'next': 'q1'},
            {'text': 'Can I borrow the Sacred Floppy?', 'do': [say('Quill', 'Only the Hero of Stronkie may touch the Sacred Floppy. Its label says: STAR CHART.')], 'next': 'hub'},
            {'text': 'Bye, Quill.', 'do': []}]},
        'q1': {'do': [say('Quill', 'Question one. What is the code of the KX-9?')],
               'choices': [{'text': '1984', 'next': 'wrong'}, {'text': '1985', 'next': 'q2'}, {'text': '2049', 'next': 'wrong'},
                           {'text': '0000 - nobody ever changes it.', 'next': 'wrong'}, {'text': 'I\'ll come back later.', 'do': []}]},
        'q2': {'do': [say('Quill', 'Correct... Question two. What did you say at Larry\'s door on Asteroid 42?')],
               'choices': [{'text': 'Open sesame.', 'next': 'wrong'}, {'text': 'Ken sent me.', 'next': 'q3'}, {'text': 'Is Larry in?', 'next': 'wrong'},
                           {'text': 'I\'m with the band.', 'next': 'wrong'}]},
        'q3': {'do': [say('Quill', 'Hmm! Correct again. Question three. What made Captain LeChuckle turn around?')],
               'choices': [{'text': 'Your ship is on fire!', 'next': 'wrong'}, {'text': 'Look behind you, a three-headed monkey!', 'next': 'pass'},
                           {'text': 'Free grog!', 'next': 'wrong'}, {'text': 'Is that a leisure suit?', 'next': 'wrong'}]},
        'wrong': {'do': [say('Quill', 'WRONG! Just like the man in the black coat!'), say('Quill', '...Ahem. Rules are rules. We start again from the beginning.')], 'next': 'q1'},
        'pass': {'do': [say('Quill', 'You ARE the Hero of Stronkie! Forgive me!'),
                        say('Quill', 'Take the Sacred Floppy. Its label says STAR CHART. Guard it with your life! ...And please bring it back.'),
                        ['give', 'sacred_floppy'], ['set', 'c2_quill_ok'], ['medal', 'c2_hero']]},
        'friend': {'do': [say('Quill', 'Hero! Is the Sacred Floppy treating you well? Not bent? Not near a magnet?')], 'next': 'hub2'},
        'hub2': {'choices': [
            {'text': 'Here: the Sacred Floppy, back where it belongs.', 'if': ['has:sacred_floppy', 'c2_printed'], 'quiet': True, 'do': [['dialogue', 'c2_quill', 'give_back']]},
            {'text': 'Who was the man in the black coat?', 'once': True, 'do': [say('Quill', 'Tall. Polite. Very interested in floppies and doors. Especially red ones. I did not like him.')], 'next': 'hub2'},
            {'text': 'See you, Quill.', 'do': []}]},
        'give_back': {'do': [P('Here, Quill. The Sacred Floppy, back where it belongs.'), ['take', 'sacred_floppy'],
                             ['set', 'c2_floppy_returned'], ['unset', 'c2_floppy_kept'], ['medal', 'c2_floppy_back'],
                             say('Quill', 'You... brought it BACK? Nobody ever brings anything back!'),
                             say('Quill', 'Hero, if you ever need a map of the catacombs under the temple... I will send one. With Edmund.')]}},
    'c2_wheel': {
        'start': {'do': [P('Let\'s see. The printout says: 13 ... 31 ... 85.')], 'next': 'w1'},
        'w1': {'do': [P('The wheel. First number...')],
               'choices': [{'text': '13', 'quiet': True, 'next': 'w2'}, {'text': '31', 'quiet': True, 'next': 'miss'}, {'text': '85', 'quiet': True, 'next': 'miss'},
                           {'text': '42', 'quiet': True, 'next': 'miss'}, {'text': 'Step back.', 'quiet': True, 'do': []}]},
        'w2': {'do': [P('Thirteen... *clunk*. Second number...')],
               'choices': [{'text': '13', 'quiet': True, 'next': 'miss'}, {'text': '31', 'quiet': True, 'next': 'w3'}, {'text': '85', 'quiet': True, 'next': 'miss'}]},
        'w3': {'do': [P('Thirty-one... *clunk*. Last number...')],
               'choices': [{'text': '13', 'quiet': True, 'next': 'miss'}, {'text': '31', 'quiet': True, 'next': 'miss'}, {'text': '85', 'quiet': True, 'next': 'look'}]},
        'miss': {'do': [P('The telescope swings to an empty bit of sky. Hm. Back to the start.')], 'next': 'w1'},
        'look': {'do': [P('Eighty-five... *CLUNK*. Now... look.'),
                        ['card', 'WoS2/cards/telescope_world.jpg', 'A silver and blue world ... with two moons.'],
                        say('Lyra', 'It\'s beautiful. It feels... familiar. Isn\'t that strange?'), ['set', 'c2_view'], ['medal', 'c2_view'],
                        P('Lyra, your shard...!'),
                        say('Voice', 'Lyra... my little star. If you can hear this, the shard has found the way home.'),
                        say('Voice', 'The path begins under the temple, behind the Red Door. Find the red key...'),
                        say('Voice', 'Come home, Lyra. I have waited so long.'),
                        say('Lyra', 'That was my mother. I know it was. I KNOW it.'),
                        say('Lyra', 'I know that world. I\'ve dreamed about it every night of my life.'),
                        ['set', 'c2_message']]}},
    'c2_gnome': {
        'start': {'do': [say('Travelling Gnome', 'Psst. Morning, hero. Want a hint?')], 'next': 'hub'},
        'hub': {'choices': [{'text': 'Yes please, a hint.', 'quiet': True, 'do': [['dialogue', 'c2_gnome', 'hint']], 'next': 'hub'},
                            {'text': 'Bye, gnome.', 'do': []}]},
        'hint': {'goto': [
            {'if': ['!c2_cake', '!c2_got_bunting'], 'node': 'h1'}, {'if': ['!c2_got_bunting'], 'node': 'h2'}, {'if': ['!c2_sail'], 'node': 'h3'},
            {'if': ['!c2_flown'], 'node': 'h4'}, {'node': 'h5'}]},
        'h1': {'do': [say('Travelling Gnome', 'Gobbo has festival leftovers. Some of them are even free. Shocking, I know.')]},
        'h2': {'do': [say('Travelling Gnome', 'Pip climbs anything for cake. ANYTHING.')]},
        'h3': {'do': [say('Travelling Gnome', 'Bix\'s glider needs a sail. Colourful bunting would do nicely.')]},
        'h4': {'do': [say('Travelling Gnome', 'The glider waits on the Lookout Tower, west of the square. Off you go!')]},
        'h5': {'do': [say('Travelling Gnome', 'You\'ve flown already? I\'m a garden gnome, I don\'t do mountains. Good luck up there!')]}},
}

# ------------------------------------------------------------------ the rest
groups = copy.deepcopy(ch1.story['groups'])
groups.update({'gtg_soon': ['c2_never'], 'gtg_delayed': [], 'moonflower_open': [], 'moonflower_closed': ['c2_never'],
               'c2_bunting_high': ['!c2_got_bunting'], 'lens_on_beast': ['!c2_got_lens'], 'lens_in_scope': ['c2_lens_in'],
               'temple_gate_closed': ['!c2_gate_open'], 'lantern_lights': ['night']})
areas = [
    {'name': 'Lookout Tower', 'spot': 'tower_top', 'radius': 450, 'music': 'village.mod'},
    {'name': 'Museum of the Old Ones', 'spot': 'museum_c', 'radius': 850, 'music': 'temple.mod'},
    {'name': 'Computer Lab of the First Age', 'spot': 'lab_c', 'radius': 850, 'music': 'temple.mod'},
    {'name': 'Observatory', 'spot': 'obs_c', 'radius': 950, 'music': 'temple.mod'},
    {'name': 'Ice Cave', 'spot': 'icecave_c', 'radius': 1400, 'music': 'cave.mod'},
    {'name': 'Sky Temple', 'spot': 'temple_c', 'radius': 2600, 'music': 'temple.mod'},
    {'name': 'Snowy Ledge', 'spot': 'ledge_c', 'radius': 2200, 'music': 'mountain.mod'},
    {'name': 'Crystal Mountains', 'spot': 'icecave_c', 'radius': 9000, 'music': 'mountain.mod'},
] + [a for a in ch1.story['areas'] if a['name'] != 'The Gorge' and a['name'] != 'Crystal Cave']

story = {
    'title': 'World of Stronkie 2 - Chapter Two: The Star Shard',
    'portraits': dict(ch1.story['portraits'], Quill='WoS2/portraits/quill.png'),
    'safe_spot': 'square_safe', 'safe_spot_name': 'Village Square / Snowy Ledge',
    'safe_spots': [{'if': ['c2_flown'], 'spot': 'ledge_land'}, {'spot': 'square_safe'}],
    'start': {'spot': 'square_ch2_start', 'do': [
        ['day'], ['card', 'WoS2/cards/square_bunting.jpg', 'CHAPTER TWO\nThe Star Shard'],
        say('Lyra', 'Pilot! Look at my shard! It started glowing at dawn, and it won\'t stop.'),
        say('Lyra', 'About last night... You only stood on my feet four times.'),
        P('Five. I didn\'t mention the one during the slow song.'),
        say('Lyra', 'I noticed. I didn\'t mind.'),
        say('Lyra', 'And look - when I hold it up, its light points... there. At the Crystal Mountains.'),
        say('Elder Zooma', 'Up there the Old Ones built an observatory, at the top of the Sky Temple. Perhaps the shard wants Lyra to look at the stars too.'),
        P('The path up there is snowed in, though.'),
        say('Elder Zooma', 'Bix has spent the whole year building the Glider Mark Two. It only needs a sail. He is at the Lookout Tower, west of the square.')]},
    'looks': [{'who': 'player', 'if': ['c2_jacket'], 'colors': [[0.92, 0.92, 0.9], [0.08, 0.09, 0.12]]},   # white shirt, dark trousers
              {'who': 'player', 'colors': [jacket, [0.08, 0.09, 0.12]]},                                    # orange flight jacket
              {'who': 'lyra', 'if': ['c2_jacket'], 'colors': [jacket, [0.82, 0.84, 0.9]]},
              {'who': 'lyra', 'colors': [[0.2, 0.35, 0.85], [0.82, 0.84, 0.9]]}],
    'items': items, 'hotspots': hotspots, 'characters': characters, 'dialogues': D, 'groups': groups, 'areas': areas,
    'cheats': [
        {'name': 'Chapter Two: skip to the Lookout Tower (sail on)', 'do': [['set', 'c2_cake'], ['set', 'c2_got_bunting'], ['set', 'c2_sail'], ['travel', 'tower_top']]},
        {'name': 'Chapter Two: skip to the Snowy Ledge', 'do': [['set', 'c2_cake'], ['set', 'c2_got_bunting'], ['set', 'c2_sail'], ['set', 'c2_flown'], ['night'], ['travel', 'ledge_land']]},
        {'name': 'Chapter Two: skip to the temple (lens + jacket)', 'do': [['set', 'c2_cake'], ['set', 'c2_got_bunting'], ['set', 'c2_sail'], ['set', 'c2_flown'], ['night'],
                                                                           ['set', 'c2_jacket'], ['set', 'c2_beast_moved'], ['set', 'c2_chicken_kept'], ['set', 'c2_got_lens'],
                                                                           ['give', 'telescope_lens'], ['travel', 'gate_stand']]},
        {'name': 'Chapter Two: skip to the telescope', 'do': [['set', 'c2_cake'], ['set', 'c2_got_bunting'], ['set', 'c2_sail'], ['set', 'c2_flown'], ['night'],
                                                              ['set', 'c2_jacket'], ['set', 'c2_beast_moved'], ['set', 'c2_chicken_kept'], ['set', 'c2_got_lens'],
                                                              ['set', 'c2_gate_open'], ['set', 'c2_quill_ok'], ['give', 'sacred_floppy'], ['give', 'star_coordinates'],
                                                              ['set', 'c2_printed'], ['set', 'c2_lens_in'], ['travel', 'telescope_stand']]},
        {'name': 'Chapter Two: back to Chapter One (restart it)', 'do': [['chapter', '1']]},
    ],
}

if __name__ == '__main__':
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    json.dump(story, open(OUT, 'w', encoding='utf-8'), indent=1, ensure_ascii=False)
    s = json.dumps(story)
    sets = set(re.findall(r'\["set", "([a-z_0-9]+)"', s)) | {'night'}
    conds = set()
    def walk(v):
        if isinstance(v, dict):
            for k, x in v.items():
                if k == 'if':
                    for c in x: conds.add(c.lstrip('!'))
                walk(x)
        elif isinstance(v, list):
            for x in v: walk(x)
    walk(story)
    ch1sets = set(re.findall(r'\["set", "([a-z_0-9]+)"', json.dumps(ch1.story))) | {'choice_help', 'choice_stay'}
    print('flags never set:', [c for c in conds if not c.startswith('has:') and c not in sets and c not in ch1sets and c != 'c2_never'])
    used = set(re.findall(r'\["give", "([a-z_]+)"', s)) | {c[4:] for c in conds if c.startswith('has:')}
    print('unknown items:', [i for i in used if i not in items])
    for d, nodes in D.items():
        for n, node in nodes.items():
            for t in [node.get('next')] + [g.get('node') for g in node.get('goto', [])] + [c.get('next') for c in node.get('choices', [])]:
                if t and t not in nodes: print('missing node', d, t)
    for a in re.findall(r'\["dialogue", "([a-z0-9_]+)"(?:, "([a-z0-9_]+)")?', s):
        if a[0] not in D: print('missing dialogue', a)
        elif a[1] and a[1] not in D[a[0]]: print('missing node', a)
    tribs = set(re.findall(r'"tribute": "([a-z_0-9]+)"', s)) | set(re.findall(r'\["tribute", "([a-z_0-9]+)"', s))
    t1 = set(re.findall(r'"tribute": "([a-z_0-9]+)"', json.dumps(ch1.story))) | set(re.findall(r'\["tribute", "([a-z_0-9]+)"', json.dumps(ch1.story)))
    print(len(tribs - t1), 'new tributes:', sorted(tribs - t1), '| total in the game:', len(tribs | t1))
    print('written', OUT)
