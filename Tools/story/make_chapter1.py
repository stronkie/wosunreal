#!/usr/bin/env python3
"""World of Stronkie 2 - Chapter One: The Festival of Two Moons.
Writes Content/StronkieData/Story/chapter1.json for the Stronkie Kit adventure engine.
(Story from the PC remake / Story Guide. TRIBUTES are optional easter eggs - never needed.)
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import json, os
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'Content', 'StronkieData', 'Story', 'chapter1.json')

def say(who, text): return ['say', who, text]
def P(text): return ['say', 'Pilot', text]
def rule(do=None, cond=None, line=None):
    r = {}
    if cond: r['if'] = cond
    if line: r['say'] = line
    if do: r['do'] = do
    return r
def pickup(item, flag, line, extra=None):
    return [rule(cond=['!' + flag], do=[P(line), ['give', item], ['set', flag]] + (extra or []))]

items = {
    'tow_rope': {'name': 'Tow Rope', 'icon': 'WoS2/items/tow_rope.png', 'look': 'A good strong tow rope from the STARRAVEN. Holds a starship. Or a bucket.'},
    'lucky_coin': {'name': 'Lucky Coin', 'icon': 'WoS2/items/lucky_coin.png', 'look': 'My lucky coin from Earth. A four-leaf clover on one side, a very old Queen on the other.'},
    'bucket_water': {'name': 'Bucket of Well Water', 'icon': 'WoS2/items/bucket_water.png', 'look': 'Cold, clear water from the Old Well.',
                     'combine': {'sky_crystal': [rule(do=[
                         P('I hold the sky crystal over the bucket... the water starts to shimmer like a night sky full of stars.'),
                         ['take', 'bucket_water'], ['take', 'sky_crystal'], ['give', 'starlit_water'], ['set', 'made_starlit'], ['medal', 'ch1_starlit']])]}},
    'starlit_water': {'name': 'Starlit Water', 'icon': 'WoS2/items/starlit_water.png', 'look': 'Well water, warmed in the light of a sky crystal. It twinkles.'},
    'rubber_chicken': {'name': 'Rubber Chicken with a Pulley', 'icon': 'WoS2/items/rubber_chicken.png', 'look': 'A rubber chicken with a pulley in the middle. I have no idea why it exists, but I feel it has a purpose.',
                       'combine': {'*': 'The chicken and that? No. The chicken has standards.'}},
    'sky_crystal': {'name': 'Sky Crystal', 'icon': 'WoS2/items/sky_crystal.png', 'look': 'A loose sky crystal. It glows with a soft, warm light.',
                    'combine': {'bucket_water': [rule(do=[P('I hold the sky crystal over the bucket... the water starts to shimmer like a night sky full of stars.'),
                                                          ['take', 'bucket_water'], ['take', 'sky_crystal'], ['give', 'starlit_water'], ['set', 'made_starlit'], ['medal', 'ch1_starlit']])]}},
    'little_crystal': {'name': 'Little Sky Crystal', 'icon': 'WoS2/items/little_crystal.png', 'look': 'A little extra sky crystal. Too small for the Moonflower, but it hums when I hold it. I\'ll keep it.'},
    'festival_ribbon': {'name': 'Festival Ribbon', 'icon': 'WoS2/items/festival_ribbon.png', 'look': 'A festival ribbon in the colours of the two moons: rose and silver-blue. For asking someone to the Moon Dance.'},
    'pocket_watch': {'name': 'Pocket Watch', 'icon': 'WoS2/items/pocket_watch.png', 'look': 'A golden pocket watch. It ticks very... anxiously. The White Rabbit dropped it. I\'ll give it back when I see him again.'},
    # tribute items (just for fun - none of them is needed)
    'kickstart_disk': {'name': 'Kickstart 1.3 Disk', 'look': 'Kickstart 1.3. Insert Workbench disk. The little hand on the screen still haunts me.'},
    'brass_lamp': {'name': 'Brass Lamp', 'look': 'A brass lamp. GET LAMP: done. Now no grue can eat me.'},
    'towel': {'name': 'Towel', 'look': 'A towel. It says DON\'T PANIC in large, friendly letters. Every hitchhiker should have one.'},
    'competition_pro': {'name': 'Competition Pro Joystick', 'look': 'A Competition Pro joystick. Click-click-click. The sound of a thousand Amiga and C64 summers.'},
    'clover': {'name': 'Four-Leaf Clover', 'look': 'A four-leaf clover. Somewhere a little snake would love to eat this. (Stronkie\'s Clover Snake)'},
    'cherries': {'name': 'Bonus Cherries', 'look': 'Bonus fruit! Worth 100 points in a certain yellow round fellow\'s maze.'},
    'monolith_coupon': {'name': 'Monolith Burger Coupon', 'look': 'MONOLITH BURGER - one free Big Monolith with Fries. Valid in this galaxy only. Don\'t eat the plastic toy.'},
}

T = lambda tid, name: ['tribute', tid, name]

hotspots = [
    # ---------------- Landing Meadow
    {'id': 'starraven', 'name': 'STARRAVEN', 'radius': 260, 'click': 260,
     'look': 'My ship, the STARRAVEN. Still a bit dusty from Part One. NOVA keeps her purring.',
     'use': [rule(cond=['!ship_open'], do=[P('Let\'s see what\'s in the cargo hatch...'), ['give', 'tow_rope'], ['give', 'lucky_coin'], ['set', 'ship_open'], ['medal', 'ch1_ship'],
                                          P('A tow rope, and my lucky coin from Earth. Never leave home without them.')]),
             rule(line='The cargo hatch is empty now. Except for one sock. Not touching that.')],
     'items': {'*': 'I don\'t need to put that back in the ship.'}},
    {'id': 'ship_plate', 'name': 'Registration Plate', 'tribute': 'kx9', 'tribute_name': 'Space Quest: KX-9, Roger Wilco, "Ken sent me"',
     'look': [rule(do=[P('Registration plate: KX-9. Last serviced by a janitor called Roger. Wilco.'), P('Somebody scratched under it: "Ken sent me." Whoever Ken is.')])]},
    {'id': 'mushroom', 'name': 'Red Mushroom', 'tribute': 'mushroom', 'tribute_name': 'A plumber\'s power-up mushroom',
     'look': 'A big red mushroom with white spots. I resist the urge to jump on it and grow twice as big.',
     'use': 'I am a pilot, not a plumber.'},
    {'id': 'purple_tree', 'name': 'Purple Tree', 'tribute': 'beanstalk', 'tribute_name': 'King\'s Quest: "You climb the beanstalk"',
     'look': 'A tall purple tree.',
     'use': [rule(do=[P('You climb the beanstalk.'), P('...Just kidding. It\'s a purple tree, and I\'m scared of heights. Ironic, for a pilot.')])]},
    {'id': 'kickstart_disk', 'name': 'Something in the Lavender', 'if': ['!took_kickstart'], 'tribute': 'kickstart', 'tribute_name': 'Amiga: Kickstart 1.3 disk',
     'look': 'Something square and blue is lying in the lavender.',
     'use': pickup('kickstart_disk', 'took_kickstart', 'A Kickstart 1.3 disk! Insert Workbench disk... some things you never forget.')},
    # ---------------- Village Square
    {'id': 'well', 'name': 'Old Well', 'radius': 220,
     'look': 'The Old Well. Older than Elder Zooma, people say. And Elder Zooma is VERY old.',
     'use': [rule(cond=['!got_water'], line='The bucket is down there somewhere. I\'d need a rope to get it up.'), rule(line='Water\'s still down there. I have enough.')],
     'items': {'tow_rope': [rule(cond=['!got_water'], do=[P('I tie the tow rope to the old bucket and lower it down... splash... and up it comes!'), ['give', 'bucket_water'], ['set', 'got_water'], ['medal', 'ch1_water']]),
                            rule(line='I already have a bucket of well water.')],
               'lucky_coin': 'Make a wish? I wish... no. That coin is too lucky to throw in a well.'}},
    {'id': 'gobbo_stall', 'name': 'Gobbo\'s Stall', 'radius': 240,
     'look': [rule(do=[P('Gobbo\'s stall. A sign says NO REFUNDS.'), P('A smaller sign says NO REFUNDS ON THE NO REFUNDS SIGN.')])]},
    {'id': 'monolith_coupon', 'name': 'Coupon on the Counter', 'if': ['!took_coupon'], 'tribute': 'monolith', 'tribute_name': 'Space Quest: Monolith Burger',
     'look': 'A crumpled coupon on Gobbo\'s counter.',
     'use': pickup('monolith_coupon', 'took_coupon', 'A Monolith Burger coupon! Gobbo says it\'s free. Hee hee. No refunds.')},
    {'id': 'gtg_poster', 'name': 'Grand Theft Glider VI Poster', 'tribute': 'gtg6', 'tribute_name': 'Grand Theft Glider VI - coming soon',
     'look': [rule(do=[P('GRAND THEFT GLIDER VI. Coming soon. "Steal the sky."'), P('I\'ve been waiting for this since Grand Theft Glider V. Which was also "coming soon".')])]},
    {'id': 'notice_board', 'name': 'Notice Board', 'tribute': 'stronkie_games', 'tribute_name': 'Stronkie Soft games on the notice board',
     'look': [rule(do=[P('LOST: twenty Stronkies. Last seen walking off a cliff in a neat line. Bring a parachute and a Christmas hat.'),
                       P('GHOST ZAPPERS: no ghost too big, no fee too small.'),
                       P('Darts tournament tonight. Bring your own darts. And a helmet.'),
                       P('Stronkie\'s Station Tycoon is hiring: must love trains, must not mind Tokyo.')])]},
    {'id': 'pocket_watch', 'name': 'Golden Pocket Watch', 'if': ['rabbit_dropped', '!got_watch'],
     'look': 'A golden pocket watch, lying on the cobbles.',
     'use': pickup('pocket_watch', 'got_watch', 'Somebody dropped this. It\'s ticking very... anxiously. I\'ll keep it safe.')},
    {'id': 'elder_door', 'name': 'Elder Zooma\'s Hut', 'radius': 200,
     'look': 'Elder Zooma\'s hut. The door is open, and it smells of old books.',
     'use': [['travel', 'library_in']]},
    {'id': 'workshop_door', 'name': 'Bix\'s Workshop', 'radius': 200,
     'look': 'Bix\'s workshop. Something inside goes PLINK... PLONK... PLINK.',
     'use': [['travel', 'workshop_in']]},
    {'id': 'fountain_tribute', 'name': 'Fountain', 'spot': 'square_c', 'radius': 330, 'click': 200, 'tribute': 'pirate_fountain', 'tribute_name': 'Monkey Island: "I wanna be a pirate"',
     'look': 'The festival fountain. Someone has tossed in a few pieces of eight. And a note: "I want to be a pirate."',
     'use': 'I\'m not fishing coins out of a fountain. I\'m a hero. Mostly.'},
    # ---------------- Elder Zooma's library
    {'id': 'garden_lore', 'name': 'Garden Lore Book', 'radius': 160,
     'look': 'A big old book on the lectern: "Garden Lore".',
     'use': [rule(do=[P('"The Great Moonflower drinks only water from the Old Well, warmed in the light of a sky crystal."'),
                      P('"Sky crystals grow in the cave beyond the gorge." Hm. The gorge... with the zip line.'), ['set', 'knows_lore']])]},
    {'id': 'monkey_painting', 'name': 'Painting', 'tribute': 'three_headed_monkey', 'tribute_name': 'Monkey Island: the three-headed monkey',
     'look': [rule(do=[P('A painting of a three-headed monkey.'), P('...Look behind you, a three-headed monkey! Ha. Never gets old.')])]},
    {'id': 'zork_book', 'name': 'Dusty Book', 'tribute': 'zork', 'tribute_name': 'Zork: "You are likely to be eaten by a grue"',
     'look': [rule(do=[P('A dusty book: "You are standing in an open field west of a white house..."'), P('In the margin somebody wrote: GET LAMP. And: beware of the grue.')])]},
    {'id': 'brass_lamp', 'name': 'Brass Lamp', 'if': ['!took_lamp'], 'tribute': 'get_lamp', 'tribute_name': 'Zork: GET LAMP',
     'look': 'An old brass lamp.',
     'use': pickup('brass_lamp', 'took_lamp', 'GET LAMP. Taken. I always wanted to say that.')},
    {'id': 'games_shelf', 'name': 'Bookshelf', 'tribute': 'stronkie_books', 'tribute_name': 'Stronkie Soft games on the bookshelf',
     'look': [rule(do=[P('"Stronkie\'s Space Trader: The Pilot\'s Handbook", "Pinball for Beginners: Four Tables, Zero Tilts",'),
                       P('"Stronkie Soft Dev Tycoon for Dummies" and "The Secret of Wurtel Island". Elder Zooma has good taste.')])]},
    {'id': 'library_exit', 'name': 'Door', 'touch': 95, 'look': 'The door back to the square.', 'use': [['travel', 'square_from_library']]},
    # ---------------- Bix's workshop
    {'id': 'junk_pile', 'name': 'Junk Pile', 'radius': 220,
     'look': 'A pile of springs, sprockets, socks and... is that a beak?',
     'use': [rule(cond=['!got_chicken'], do=[P('Spring, spring, sprocket, sock... and a rubber chicken with a pulley in the middle?'), ['give', 'rubber_chicken'], ['set', 'got_chicken'], ['medal', 'ch1_chicken'],
                                             say('Bix', 'Oh, that old thing! Take it. It never worked as a doorbell.')]),
             rule(line='Just junk now. Very organised junk.')]},
    {'id': 'block_crates', 'name': 'Crates', 'tribute': 'blocks', 'tribute_name': 'Stronkie\'s Blocks (falling blocks)',
     'look': [rule(do=[P('Crates stacked in falling-block shapes. A T-piece and an S-piece.'), P('One long straight piece would clear the whole row. It never comes. It never ever comes.')])]},
    {'id': 'kickstart_shelf', 'name': 'Disk Shelf', 'tribute': 'kickstart_shelf', 'tribute_name': 'Amiga Kickstart disks: 1.2, 1.3, 2.04, 3.1',
     'look': 'Kickstart disks: 1.2, 1.3, 2.04, 3.1. One is labelled "DO NOT INSERT - GURU INSIDE".'},
    {'id': 'guru_tablet', 'name': 'Stone Tablet', 'tribute': 'guru', 'tribute_name': 'Amiga: Guru Meditation',
     'look': [rule(do=[P('A stone tablet: "Software Failure. Press left mouse button to continue. GURU MEDITATION #00000004".'), say('Bix', 'I use it as a coaster. The guru does not mind.')])]},
    {'id': 'competition_pro', 'name': 'Joystick', 'if': ['!took_joystick'], 'tribute': 'competition_pro', 'tribute_name': 'C64 / Amiga: Competition Pro joystick',
     'look': 'A black joystick with a red fire button.',
     'use': pickup('competition_pro', 'took_joystick', 'A Competition Pro! Click-click-click. Bix says I can have it, he uses a pogo stick now.')},
    {'id': 'rc_car', 'name': 'Little Car', 'tribute': 'rc_cup', 'tribute_name': 'Stronkie\'s RC Cup',
     'look': 'A little orange RC car with a number 1 on the side. Bix is training for Stronkie\'s RC Cup.'},
    {'id': 'workshop_exit', 'name': 'Door', 'touch': 95, 'look': 'The door back to the square.', 'use': [['travel', 'square_from_workshop']]},
    # ---------------- Moonflower Garden
    {'id': 'garden_gate', 'name': 'Garden Gate', 'look': 'The gate to the Moonflower Garden. It squeaks in E-flat.'},
    {'id': 'moonflower', 'name': 'Great Moonflower', 'radius': 300, 'stand': 'moonflower_stand',
     'look': [rule(cond=['moonflower_bloomed'], line='The Great Moonflower glows like a little moon. Lyra hasn\'t stopped smiling.'),
              rule(line='The Great Moonflower. Closed up tight, like it\'s waiting for something.')],
     'use': [rule(cond=['!moonflower_bloomed'], line='I can\'t open a flower by hand. Well, I could. But I think Lyra would never speak to me again.'), rule(line='Best not touch it. It\'s perfect.')],
     'items': {'starlit_water': [rule(do=[P('Water from the Old Well, warmed in the light of a sky crystal...'), ['take', 'starlit_water'], ['set', 'moonflower_bloomed'], ['sfx', 'medal'],
                                          ['medal', 'ch1_bloom'], say('Lyra', 'It\'s... it\'s blooming! Oh! It glows like a little moon!'), ['glow', 'pip', '1']])],
               'bucket_water': 'Plain cold well water. The old lore said it must be warmed in the light of a sky crystal first.',
               '*': 'The Moonflower doesn\'t want that.'}},
    {'id': 'sierra_sign', 'name': 'Sign', 'tribute': 'sierra_dead_end', 'tribute_name': 'Sierra: the dead end (not here!)',
     'look': [rule(do=[P('"THIS IS A SIERRA DEAD END."'), P('"Luckily this is NOT a Sierra game. You cannot get stuck here." Phew.')])]},
    {'id': 'standing_stone', 'name': 'Standing Stone', 'tribute': 'stoneage', 'tribute_name': 'Stronkie\'s StoneAge',
     'look': 'A standing stone, carved with a little caveman holding a yo-yo. Somebody\'s StoneAge adventure, a long time ago.'},
    {'id': 'clover', 'name': 'Clover', 'if': ['!took_clover'], 'tribute': 'clover_snake', 'tribute_name': 'Stronkie\'s Clover Snake',
     'look': 'A patch of clover. One of them has four leaves!',
     'use': pickup('clover', 'took_clover', 'A four-leaf clover. Lucky! A certain snake would love this.')},
    # ---------------- the gorge
    {'id': 'zip_start', 'name': 'Zip Line', 'radius': 160, 'stand': 'zip_start_stand',
     'look': 'The zip line across the gorge. The trolley broke - only the cable is left.',
     'use': 'I\'m not hanging on with my bare hands. I need something that rolls on a cable.',
     'items': {'rubber_chicken': [rule(do=[P('A rubber chicken with a pulley... on a zip line. This can only go well.'), P('WHEEEEEEEEEEE!'), ['travel', 'cave_arrive'],
                                          ['set', 'crossed_gorge'], ['medal', 'ch1_wheee'], ['tribute', 'rubber_chicken', 'Monkey Island: the rubber chicken with a pulley']])]}},
    {'id': 'gorge_edge', 'name': 'Edge of the Gorge', 'tribute': 'you_have_died', 'tribute_name': 'Sierra: "You have died" (just kidding)',
     'look': 'A long, long way down.',
     'use': [rule(do=[P('Maybe I can climb down...'), ['card', '', 'YOU HAVE DIED.\n\nRestore, Restart or Quit?\n\n...Just kidding. You can\'t die in a Stronkie game.'], P('I\'ll take the zip line instead.')])]},
    {'id': 'towel', 'name': 'Towel', 'if': ['!took_towel'], 'tribute': 'dont_panic', 'tribute_name': 'Hitchhiker\'s Guide: DON\'T PANIC',
     'look': 'A yellow towel tied to the zip line post.',
     'use': pickup('towel', 'took_towel', 'A towel with DON\'T PANIC on it. Every space traveller needs one.')},
    {'id': 'zip_end', 'name': 'Zip Line', 'radius': 220,
     'look': 'The zip line back across the gorge.',
     'use': [rule(do=[P('Back across! WHEEEEE!'), ['travel', 'gorge_return']])]},
    # ---------------- Crystal Cave
    {'id': 'crystal_loose', 'name': 'Loose Sky Crystal', 'if': ['!got_crystal'], 'radius': 180,
     'look': 'A loose sky crystal, glowing softly in the dark.',
     'use': pickup('sky_crystal', 'got_crystal', 'A sky crystal. It feels warm, like a little piece of sunshine.', [['medal', 'ch1_crystal']])},
    {'id': 'crystal_little', 'name': 'Little Crystal in the Wall', 'if': ['!got_little'], 'radius': 180,
     'look': 'A little extra sky crystal, stuck in the wall.',
     'use': pickup('little_crystal', 'got_little', 'A little extra crystal. It hums when I hold it. I have a feeling I\'ll need this later.')},
    {'id': 'pixel_painting', 'name': 'Pixel Painting', 'tribute': 'pixel_art', 'tribute_name': 'Amiga / C64: chunky pixel art',
     'look': 'A painting made of big square pixels: a rainbow and a sun. Somebody on Stronkie had a 16-colour palette and a dream.'},
    {'id': 'grue_tunnel', 'name': 'Dark Tunnel', 'tribute': 'grue', 'tribute_name': 'Zork: the grue',
     'look': 'It is pitch black. You are likely to be eaten by a grue.',
     'use': [rule(cond=['has:brass_lamp'], line='With the lamp it\'s just a tunnel. The grue left a note: "Back in Chapter Four."'),
             rule(line='It is pitch black. You are likely to be eaten by a grue. I\'m not going in without a lamp.')]},
    {'id': 'pacman_wall', 'name': 'Carvings', 'tribute': 'pacman', 'tribute_name': 'Pac-Man: dots and cherries',
     'look': 'Little dots in a row, carved in the rock... and two cherries at the end.',
     'use': pickup('cherries', 'took_cherries', 'Bonus fruit! Waka waka.')},
]

characters = {
    'pip': {'name': 'Pip', 'type': 'plush', 'portrait': 'pip',
            'plush': {'height': 80, 'body': [0.12, 0.25, 0.66], 'belly': [0.42, 0.58, 0.9], 'ears': 1},
            'places': [{'if': ['!pip_ran'], 'spot': 'pip_meadow'}, {'spot': 'pip_square'}],
            'look': 'Pip. Small, blue, loud, hungry. His ears glow when he\'s happy, which is always.',
            'talk': [['dialogue', 'pip']]},
    'lyra': {'name': 'Lyra', 'type': 'human', 'mesh': 'quinn', 'colors': [[0.55, 0.72, 0.95], [0.5, 0.2, 0.1]],
             'places': [{'if': ['dance_yes'], 'spot': 'lyra_square'}, {'spot': 'lyra_garden'}],
             'look': 'Lyra. Keeper of the Moonflower Garden. Long blue dress, and a star shard glowing on a string around her neck.',
             'talk': [['dialogue', 'lyra']]},
    'zooma': {'name': 'Elder Zooma', 'type': 'plush',
              'plush': {'height': 110, 'body': [0.7, 0.7, 0.72], 'belly': [0.85, 0.85, 0.86], 'ears': 2, 'bunny_head': True, 'apron': True, 'apron_color': [0.12, 0.2, 0.42], 'stick': True},
              'places': [{'spot': 'zooma_spot'}],
              'look': 'Elder Zooma. Old, silver-white, wise and warm. And he leans on his walking stick like it owes him money.',
              'talk': [['dialogue', 'zooma']]},
    'bix': {'name': 'Bix', 'type': 'plush',
            'plush': {'height': 92, 'body': [0.14, 0.3, 0.7], 'belly': [0.45, 0.6, 0.9], 'ears': 1, 'goggles': True, 'apron': True, 'apron_color': [0.42, 0.24, 0.1]},
            'places': [{'spot': 'bix_spot'}],
            'look': 'Bix the inventor. Goggles, leather apron, and a little smoke coming from his left ear.',
            'talk': [['dialogue', 'bix']]},
    'gobbo': {'name': 'Gobbo', 'type': 'plush',
              'plush': {'height': 98, 'body': [0.14, 0.3, 0.72], 'belly': [0.45, 0.6, 0.9], 'ears': 1, 'hat': True, 'hat_color': [0.33, 0.2, 0.09], 'scarf': True, 'scarf_color': [0.95, 0.45, 0.08], 'apron': True},
              'places': [{'spot': 'gobbo_spot'}],
              'look': 'Gobbo, the trader. Brown hat, orange scarf, and a little badge: "Ask me about LOOM".',
              'talk': [['dialogue', 'gobbo']],
              'items': {'lucky_coin': [rule(cond=['!has:festival_ribbon', '!dance_yes'], do=[['dialogue', 'gobbo', 'trade']])],
                        'pocket_watch': [rule(do=[say('Gobbo', 'Hee hee! A watch! I\'ll give you... no. That\'s the Rabbit\'s. Even Gobbo has rules. One rule.')])],
                        '*': [rule(do=[say('Gobbo', 'Hee hee! Gobbo doesn\'t buy, Gobbo sells! NO REFUNDS!')])]}},
    'rabbit': {'name': 'White Rabbit', 'type': 'plush', 'portrait': 'rabbit',
               'plush': {'height': 48, 'body': [0.72, 0.72, 0.74], 'belly': [0.85, 0.85, 0.86], 'ears': 2, 'bunny_head': True, 'waistcoat': True},
               'places': [{'if': ['rabbit_here'], 'spot': 'rabbit_enter'}],
               'look': 'A small white rabbit in a waistcoat, checking his empty watch pocket again and again.',
               'talk': [['dialogue', 'rabbit']],
               'items': {'pocket_watch': [rule(do=[say('White Rabbit', 'My watch! No - no time! Keep it safe for me! I\'ll find you later! Much later! I\'m late!')])]}},
    'gnome': {'name': 'Travelling Gnome', 'type': 'plush',
              'plush': {'height': 55, 'body': [0.15, 0.3, 0.7], 'belly': [0.9, 0.85, 0.75], 'ears': 0, 'gnome': True},
              'places': [{'spot': 'gnome_spot'}],
              'look': 'A garden gnome with a backpack full of travel stickers. He winks at me. Gnomes don\'t wink. This one does.',
              'talk': [['dialogue', 'gnome']]},
}

dialogues = {
    'pip': {
        'start': {'goto': [{'if': ['dance_yes'], 'node': 'dance'}, {'if': ['moonflower_bloomed'], 'node': 'bloom'}],
                  'do': [say('Pip', 'Do you have cake? Do you? The festival has cake! Gobbo says the cake has NO REFUNDS!')], 'next': 'hub'},
        'bloom': {'do': [['glow', 'pip', '1'], say('Pip', 'The Moonflower is GLOWING! My ears are glowing! EVERYTHING IS GLOWING!')], 'next': 'hub'},
        'dance': {'do': [say('Pip', 'WOO-HOO! You asked her! I KNEW IT! Now dance! And then cake!')]},
        'hub': {'choices': [
            {'text': 'What should I do first, Pip?', 'do': [say('Pip', 'Lyra is in the Moonflower Garden, north of the square. She looks sad. You should cheer her up. With cake. Or by being a hero. Cake is easier.')], 'next': 'hub'},
            {'text': 'Seen anything strange today?', 'once': True, 'do': [say('Pip', 'A rabbit in a waistcoat ran past shouting "I\'m late!" He dropped something shiny on the cobbles.')], 'next': 'hub'},
            {'text': 'No cake yet, sorry. Bye!', 'do': [say('Pip', 'Awww.')]}]}},
    'lyra': {
        'start': {'goto': [{'if': ['dance_yes'], 'node': 'after_yes'}, {'if': ['moonflower_bloomed', 'has:festival_ribbon'], 'node': 'ask'},
                           {'if': ['moonflower_bloomed'], 'node': 'bloomed'}, {'if': ['met_lyra'], 'node': 'again'}],
                  'do': [P('Uh. Hi. Hello. Good... evening-ish.'), say('Lyra', 'Hello. You must be the pilot from Earth. Pip has told me everything about you.'),
                         P('Everything? Even the part with the... never mind.'), ['set', 'met_lyra']], 'next': 'hub'},
        'again': {'do': [say('Lyra', 'Hello again, pilot.')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'Why does the Moonflower look so sad?', 'once': True, 'do': [
                say('Lyra', 'The Great Moonflower always blooms for the Festival of Two Moons. This year it won\'t open. Without its light there is no Moon Dance.'),
                say('Lyra', 'Elder Zooma knows the old garden lore. Maybe he knows what it needs.'), ['set', 'knows_moonflower']], 'next': 'hub'},
            {'text': 'What is that glowing stone on your necklace?', 'once': True, 'do': [
                say('Lyra', 'A star shard. I\'ve had it since I was a baby.'),
                say('Lyra', 'Sometimes I look up at the sky and feel that somebody out there is looking back.')], 'next': 'hub'},
            {'text': 'Are you going to the Moon Dance?', 'once': True, 'if': ['knows_moonflower'], 'do': [
                say('Lyra', 'If the Moonflower blooms. Everyone dances under the two moons.'),
                say('Lyra', 'Just... so you know. In case you meet anyone. Who you would like to ask.'), ['set', 'lyra_hint']], 'next': 'hub'},
            {'text': 'I\'ll see what I can do. Bye!', 'do': []}]},
        'bloomed': {'do': [say('Lyra', 'You did it! The Moonflower is glowing! Pilot... thank you.')], 'next': 'hub2'},
        'hub2': {'choices': [
            {'text': 'How do you ask someone to the Moon Dance here?', 'if': ['!has:festival_ribbon'], 'do': [
                say('Lyra', 'You give them a festival ribbon. In the colours of the two moons.'), say('Lyra', 'Gobbo sells them. For a coin from far away, he says.')], 'next': 'hub2'},
            {'text': 'See you later!', 'do': []}]},
        'ask': {'do': [say('Lyra', 'The Moonflower is glowing... and is that a festival ribbon?')],
                'choices': [
                    {'text': 'Lyra, would you go to the Moon Dance with me?', 'line': 'Lyra, would you... uh... w-would you go to the Moon Dance... with me?',
                     'do': [['take', 'festival_ribbon'], say('Lyra', 'Yes. Yes, I would love to.'), say('Pip', 'WOO-HOO! I KNEW IT!'), ['glow', 'pip', '1'],
                            ['set', 'dance_yes'], ['medal', 'ch1_ask'], say('Lyra', 'Meet me at the square when the two moons are up.'),
                            ['night'], ['travel', 'square_dance_start'], ['look', 'moons', '3.5'], say('NOVA', 'Two full moons rising. Party protocol engaged.'), ['dialogue', 'dance']]},
                    {'text': 'Not yet... I\'ll be right back.', 'do': []}]},
        'after_yes': {'do': [say('Lyra', 'The moons are up. Shall we dance?')],
                      'choices': [{'text': 'Let\'s dance!', 'quiet': True, 'do': [['dialogue', 'dance']]}, {'text': 'In a moment.', 'do': []}]}},
    'dance': {
        'start': {'do': [['dance', '22'], say('Lyra', 'You dance like a pilot.'), P('Is that good?'), say('Lyra', 'It is perfect.'),
                         ['set', 'shard_glow'], say('Lyra', 'My star shard... it\'s glowing. And look - it\'s pointing at the stars!'),
                         say('Lyra', 'Pilot... I think someone out there is calling me.')],
                  'choices': [
                      {'text': 'Then I\'ll help you find them. Whoever they are, wherever they are.', 'do': [
                          say('Lyra', 'You promise?'), P('Pilot\'s honour. And that\'s the strongest kind.'),
                          ['set', 'choice_help'], ['unset', 'choice_stay'], ['medal', 'ch1_end'],
                          ['end', 'End of Chapter One.\n\nTo be continued in Chapter Two: The Star Shard.', '2']]},
                      {'text': 'Whatever is out there... I\'ll stay right here with you. On Stronkie.', 'do': [
                          say('Lyra', 'Even if the stars call me away?'), P('Then they\'ll have to call louder.'),
                          ['set', 'choice_stay'], ['unset', 'choice_help'], ['medal', 'ch1_end'],
                          ['end', 'End of Chapter One.\n\nTo be continued in Chapter Two: The Star Shard.', '2']]}]}},
    'zooma': {
        'start': {'goto': [{'if': ['met_zooma'], 'node': 'again'}],
                  'do': [say('Elder Zooma', 'Ah, the pilot from Earth. Welcome back to Stronkie, my boy. Mind the stack of books, it bites.'), ['set', 'met_zooma']], 'next': 'hub'},
        'again': {'do': [say('Elder Zooma', 'Back again? Good, good. Sit, sit.')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'Lyra says the Moonflower won\'t bloom.', 'if': ['knows_moonflower'], 'do': [
                say('Elder Zooma', 'Hmm. The old lore. The Great Moonflower drinks only water from the Old Well...'),
                say('Elder Zooma', '...warmed in the light of a sky crystal. Sky crystals grow in the cave beyond the gorge.'),
                say('Elder Zooma', 'But the zip line trolley broke last spring. You would need something else to ride the cable.'), ['set', 'knows_lore']], 'next': 'hub'},
            {'text': 'Tell me about Lyra.', 'once': True, 'do': [
                say('Elder Zooma', 'Twenty years ago a little silver star-pod fell into my garden. Inside was a baby.'),
                say('Elder Zooma', 'She had that star shard in her tiny hand. We named her Lyra. She has been my granddaughter ever since.')], 'next': 'hub'},
            {'text': 'Nice painting.', 'once': True, 'do': [
                say('Elder Zooma', 'A gift from a pirate who sailed past. He said to look behind me whenever I see it. I never understood why.'),
                ['tribute', 'look_behind_you', 'Monkey Island: "Look behind you!"']], 'next': 'hub'},
            {'text': 'Thanks, Elder. Bye!', 'do': []}]}},
    'bix': {
        'start': {'do': [say('Bix', 'Careful! That pile is not a mess, it is organised chaos. Very important difference.')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'What are you building?', 'once': True, 'do': [
                say('Bix', 'A glider! For when Grand Theft Glider VI finally comes out. I want to practise stealing the sky.'),
                ['tribute', 'gtg_bix', 'Grand Theft Glider VI (Bix is ready)']], 'next': 'hub'},
            {'text': 'Can I search your junk pile?', 'once': True, 'do': [
                say('Bix', 'Take what you need! Except the left sock. The left sock is load-bearing.')], 'next': 'hub'},
            {'text': 'The zip line trolley is broken...', 'if': ['knows_lore', '!got_chicken'], 'do': [
                say('Bix', 'Anything with a pulley will ride that cable. I put a pulley in... something. Check the pile!')], 'next': 'hub'},
            {'text': 'Nice shoes. Very... retro.', 'once': True, 'do': [
                say('Bix', 'Thank you! I am selling these fine leather shoes! ...No I am not, they are mine.'),
                ['tribute', 'fine_leather', 'Monkey Island: "I am selling these fine leather jackets"']], 'next': 'hub'},
            {'text': 'Bye, Bix.', 'do': []}]}},
    'gobbo': {
        'start': {'do': [say('Gobbo', 'Hee hee! Welcome to Gobbo\'s! Everything must go! NO REFUNDS!')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'That ribbon in the colours of the two moons...', 'if': ['!has:festival_ribbon', '!dance_yes'], 'do': [
                say('Gobbo', 'Hee hee! A festival ribbon! For asking somebody special to the Moon Dance.'),
                say('Gobbo', 'One coin. A REAL coin. From far away. Not a button. Gobbo knows buttons.')], 'next': 'hub'},
            {'text': 'Here: a real coin from Earth. For the ribbon.', 'if': ['has:lucky_coin', '!has:festival_ribbon', '!dance_yes'], 'quiet': True, 'do': [['dialogue', 'gobbo', 'trade']]},
            {'text': 'Is that a leisure suit?', 'once': True, 'do': [
                say('Gobbo', 'A genuine leisure suit! It is... a suit. For leisure. Very popular with a man called Larry.'),
                say('Gobbo', 'What happens in the leisure suit stays in the leisure suit. Hee hee!'),
                ['tribute', 'leisure_suit', 'Leisure Suit Larry: the leisure suit']], 'next': 'hub'},
            {'text': 'What\'s in the green bottle?', 'once': True, 'do': [
                say('Gobbo', 'GROG! Left by a pirate. Contains rum, axle grease, battery acid and a little bit of SCUMM. Melts mugs. NO REFUNDS.'),
                ['tribute', 'grog', 'Monkey Island: grog']], 'next': 'hub'},
            {'text': 'What does your badge say?', 'once': True, 'do': [
                say('Gobbo', '"Ask me about LOOM." Nobody ever asks. Hee hee... *sniff*.'),
                P('Tell me about LOOM.'), say('Gobbo', 'REALLY? Oh! It is about weaving! And music! And swans! I have waited SO long! Hee hee hee!'),
                ['tribute', 'loom', 'LucasArts: "Ask me about LOOM"']], 'next': 'hub'},
            {'text': 'Do you sell climbing gear? For beanstalks?', 'once': True, 'do': [
                say('Gobbo', 'Beanstalks? Hee hee. Last guy who climbed one came back with a golden egg and three new enemies.')], 'next': 'hub'},
            {'text': 'Just looking. Bye!', 'do': [say('Gobbo', 'Looking is free! Hee hee! Touching is NO REFUNDS.')]}]},
        'trade': {'do': [P('Here. A real coin. From Earth - you can\'t get any farther away than that.'), say('Gobbo', 'Ooooh! Shiny! Clover on one side, an old lady on the other! Hee hee! Deal!'),
                         ['take', 'lucky_coin'], ['give', 'festival_ribbon'], ['medal', 'ch1_ribbon'], say('Gobbo', 'Good luck at the Moon Dance! NO REFUNDS on broken hearts!')]}},
    'rabbit': {
        'start': {'do': [say('White Rabbit', 'I\'m late! I\'m late! For a very important date!'), say('White Rabbit', 'And my watch! Where is my watch? No time, no time!')],
                  'choices': [{'text': 'Can I help?', 'do': [say('White Rabbit', 'No time! Find me later. Much later! Chapter... something!')]},
                              {'text': 'Calm down, rabbit.', 'do': [say('White Rabbit', 'Calm? CALM? Do you know what time it is? Neither do I! That\'s the problem!')]}]}},
    'gnome': {
        'start': {'do': [say('Travelling Gnome', 'Psst. I travel. I see things. Want a hint?')], 'next': 'hub'},
        'hub': {'choices': [
            {'text': 'Yes please, a hint.', 'quiet': True, 'do': [['dialogue', 'gnome', 'hint']], 'next': 'hub'},
            {'text': 'Where have you travelled?', 'once': True, 'do': [
                say('Travelling Gnome', 'Everywhere! Paris. The Moon. A kingdom called Daventry - lovely beanstalks, don\'t climb them.'),
                say('Travelling Gnome', 'And Larry\'s Lounge on Lumara. What happens in Larry\'s stays in Larry\'s.'),
                ['tribute', 'gnome_travels', 'King\'s Quest + Larry: the gnome\'s travels']], 'next': 'hub'},
            {'text': 'Do you have any advice for a space traveller?', 'once': True, 'do': [
                say('Travelling Gnome', 'Don\'t panic. Always know where your towel is. And never trust a janitor called Roger with your spaceship.'),
                ['tribute', 'gnome_advice', 'Hitchhiker\'s + Space Quest advice']], 'next': 'hub'},
            {'text': 'Bye, gnome.', 'do': []}]},
        'hint': {'goto': [
            {'if': ['!ship_open'], 'node': 'h1'}, {'if': ['!knows_moonflower'], 'node': 'h2'}, {'if': ['!got_water', '!made_starlit'], 'node': 'h3'},
            {'if': ['!got_chicken'], 'node': 'h4'}, {'if': ['!got_crystal'], 'node': 'h5'}, {'if': ['!made_starlit'], 'node': 'h6'},
            {'if': ['!moonflower_bloomed'], 'node': 'h7'}, {'if': ['!has:festival_ribbon', '!dance_yes'], 'node': 'h8'}, {'if': ['!dance_yes'], 'node': 'h9'}, {'node': 'h10'}]},
        'h1': {'do': [say('Travelling Gnome', 'Your spaceship has a cargo hatch. Pilots keep useful things in cargo hatches.')]},
        'h2': {'do': [say('Travelling Gnome', 'Talk to Lyra. Ask her why the Moonflower is so sad.')]},
        'h3': {'do': [say('Travelling Gnome', 'The Old Well in the square. A pilot with a rope could get some water up.')]},
        'h4': {'do': [say('Travelling Gnome', 'Bix\'s junk pile has the strangest things. Even poultry. With pulleys.')]},
        'h5': {'do': [say('Travelling Gnome', 'Sky crystals grow in the cave beyond the gorge, east of the square. Anything with a pulley will ride the zip line.')]},
        'h6': {'do': [say('Travelling Gnome', 'Crystal light and well water. Put them together. In your pockets, I mean.')]},
        'h7': {'do': [say('Travelling Gnome', 'The Moonflower is thirsty. For starlit water.')]},
        'h8': {'do': [say('Travelling Gnome', 'Gobbo sells festival ribbons. For a coin from very far away. Like... Earth.')]},
        'h9': {'do': [say('Travelling Gnome', 'You have a ribbon. Lyra is right there. What are you waiting for, a gnome\'s permission? Granted!')]},
        'h10': {'do': [say('Travelling Gnome', 'Go dance! Why are you talking to a gnome?')]}},
}

# everything Chapter One leaves behind (for the DEV "start Chapter Two" cheats)
CH1_DONE = [['set', f] for f in ('rabbit_event', 'rabbit_dropped', 'ship_open', 'got_water', 'got_chicken', 'knows_moonflower', 'knows_lore', 'crossed_gorge', 'got_crystal',
                                 'got_little', 'made_starlit', 'moonflower_bloomed', 'pip_ran', 'met_lyra', 'met_zooma', 'dance_yes', 'shard_glow', 'chapter_done', 'got_watch')] + \
           [['give', 'rubber_chicken'], ['give', 'little_crystal'], ['give', 'pocket_watch'], ['take', 'lucky_coin'], ['take', 'festival_ribbon'],
            ['take', 'tow_rope'], ['take', 'bucket_water'], ['take', 'starlit_water'], ['take', 'sky_crystal']]

story = {
    'title': 'World of Stronkie 2 - Chapter One: The Festival of Two Moons',
    'portraits': {'Pilot': 'WoS2/portraits/pilot.png', 'Lyra': 'WoS2/portraits/lyra.png', 'Pip': 'WoS2/portraits/pip.png', 'Bix': 'WoS2/portraits/bix.png',
                  'Elder Zooma': 'WoS2/portraits/zooma.png', 'Gobbo': 'WoS2/portraits/gobbo.png', 'White Rabbit': 'WoS2/portraits/rabbit.png'},
    'start': {'spot': 'meadow_start', 'do': [
        ['card', 'WoS2/cards/meadow.jpg', 'CHAPTER ONE\nThe Festival of Two Moons'],
        say('NOVA', 'STARRAVEN down safe in the Landing Meadow. One year after Part One. Try not to save the galaxy this time. It is a holiday.'),
        P('Copy that, NOVA. Just a holiday. Festival, cake, no galaxy.'),
        say('Pip', 'CAKE? Did somebody say cake? The festival has cake! I\'m going to the village! Last one there is a space slug!'),
        ['glow', 'pip', '1'], ['set', 'pip_ran'], P('Pip! ...And he\'s gone. Well, the village is east. Let\'s go.')]},
    'items': items,
    'hotspots': hotspots,
    'characters': characters,
    'dialogues': dialogues,
    'groups': {'gtg_soon': [], 'gtg_delayed': ['c2_never'], 'c2_bunting_high': ['c2_never'], 'lens_in_scope': ['c2_never'],
               'moonflower_closed': ['!moonflower_bloomed'], 'moonflower_open': ['moonflower_bloomed'], 'lantern_lights': [],
               'crystal_loose': ['!got_crystal'], 'crystal_little': ['!got_little'], 'pocket_watch': ['rabbit_dropped', '!got_watch'], 'kickstart_disk': ['!took_kickstart'],
               'brass_lamp': ['!took_lamp'], 'competition_pro': ['!took_joystick'], 'towel': ['!took_towel'], 'clover': ['!took_clover'], 'cherries': ['!took_cherries']},
    'areas': [
        {'name': 'Elder Zooma\'s Library', 'spot': 'library_c', 'radius': 1200, 'music': 'indoor.mod'},
        {'name': 'Bix\'s Workshop', 'spot': 'workshop_c', 'radius': 1200, 'music': 'indoor.mod'},
        {'name': 'Landing Meadow', 'spot': 'meadow_c', 'radius': 4200, 'music': 'meadow.mod', 'night_music': 'garden.mod'},
        {'name': 'Moonflower Garden', 'spot': 'garden_c', 'radius': 2600, 'music': 'garden.mod', 'night_music': 'moondance.mod'},
        {'name': 'Crystal Cave', 'spot': 'cave_c', 'radius': 3200, 'music': 'cave.mod'},
        {'name': 'The Gorge', 'spot': 'gorge_c', 'radius': 2200, 'music': 'gorge.mod'},
        {'name': 'Village Square', 'spot': 'square_c', 'radius': 4200, 'music': 'village.mod', 'night_music': 'moondance.mod',
         'enter_radius': 1500,   # the rabbit comes when you are in the middle of the square
         # the White Rabbit: once, the first time you come to the square
         'enter': [rule(cond=['!rabbit_event', '!got_watch'], do=[
             ['set', 'rabbit_event'], ['set', 'rabbit_here'], ['sfx', 'rabbit_late'],
             ['run', 'rabbit', '@player', '1.7'],
             say('White Rabbit', 'I\'m late! I\'m late! For a very important date!'),
             say('White Rabbit', 'No time to say hello - goodbye! Oh my ears and whiskers, how late it\'s getting!'),
             ['drop', 'pocket_watch', 'rabbit'], ['set', 'rabbit_dropped'], ['sfx', 'watch_drop'],
             ['run', 'rabbit', 'rabbit_exit', '2.4'],
             ['unset', 'rabbit_here'],
             P('A white rabbit in a waistcoat... and he dropped something golden on the ground!')])]}],
    'dance': {'partner': 'lyra', 'music': 'moondance.mod',
              'lyrics': ['"Two moons rising..."', '"...one heart beating..."', '"...dance until the stars go home..."', '"Two moons rising, one heart beating..."', '"...dance until the stars go home."']},
    'safe_spot': 'square_safe', 'safe_spot_name': 'Village Square',
    'cheats': [
        {'name': 'Chapter Two: start (Chapter One done, promise A - help her)', 'do': CH1_DONE + [['set', 'choice_help'], ['unset', 'choice_stay'], ['chapter', '2']]},
        {'name': 'Chapter Two: start (Chapter One done, promise B - stay)', 'do': CH1_DONE + [['set', 'choice_stay'], ['unset', 'choice_help'], ['chapter', '2']]},
        {'name': 'Chapter One: skip to the Moon Dance', 'do': [['set', 'ship_open'], ['set', 'got_water'], ['set', 'got_chicken'], ['set', 'knows_moonflower'], ['set', 'knows_lore'],
                                                              ['set', 'crossed_gorge'], ['set', 'got_crystal'], ['set', 'got_little'], ['set', 'made_starlit'], ['set', 'moonflower_bloomed'],
                                                              ['set', 'pip_ran'], ['set', 'met_lyra'], ['give', 'rubber_chicken'], ['give', 'little_crystal'], ['give', 'festival_ribbon'],
                                                              ['travel', 'moonflower_stand']]},
        {'name': 'Chapter One: make the Moonflower bloom', 'do': [['set', 'moonflower_bloomed']]},
    ],
}

if __name__ == '__main__':
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    json.dump(story, open(OUT, 'w', encoding='utf-8'), indent=1, ensure_ascii=False)

    # --- sanity check: every condition flag is set somewhere, every dialogue/node exists, items exist
    s = json.dumps(story)
    import re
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
    missing = [c for c in conds if not c.startswith('has:') and c not in sets and c != 'c2_never' and not c.startswith('c2_') and not c.startswith('chapter')]
    items_used = set(re.findall(r'\["give", "([a-z_]+)"', s)) | {c[4:] for c in conds if c.startswith('has:')}
    print('flags never set:', missing)
    print('unknown items:', [i for i in items_used if i not in items])
    for d, nodes in dialogues.items():
        for n, node in nodes.items():
            for t in [node.get('next')] + [g.get('node') for g in node.get('goto', [])] + [c.get('next') for c in node.get('choices', [])]:
                if t and t not in nodes: print('missing node', d, t)
    for a in re.findall(r'\["dialogue", "([a-z]+)"(?:, "([a-z0-9_]+)")?', s):
        if a[0] not in dialogues: print('missing dialogue', a)
        elif a[1] and a[1] not in dialogues[a[0]]: print('missing node', a)
    tribs = set(re.findall(r'"tribute": "([a-z_0-9]+)"', s)) | set(re.findall(r'\["tribute", "([a-z_0-9]+)"', s))
    print(len(tribs), 'tributes:', sorted(tribs))
    print('written', OUT)
