-- Double Trouble
-- Copyright (c) 2026 1Matzh. All rights reserved.
-- Contributions to Double Trouble are allowed under the Double Trouble Code Use and Contribution License.
-- See LICENSE in the repository or the release package for the full terms.

-- Stock 1.0.2.1 unique configurations and compatible component slots.
-- Measured grips use meters and ZXY Euler angles in radians relative to SKEL_L_Hand.
-- The grip test checks which base specs the game classifies as shortarms.
return {
    [0x241C85A2]={
        slots={
            {0x01C17DCF, 0x048E8369, 0x813A00C0, 0xADCAFAFA, 0xB0EC301E, 0xC5304039, 0xDA0E37F8},
            {0x136B939B, 0x3D6BDF66, 0xE38DD338},
            {0x38065D83, 0x555E2464, 0x71500633, 0x71CE2F14, 0x7334A196, 0x9B775A81, 0xD01BFE8C},
            {0x8DF9C969, 0x9B4BD939},
            {0x1878BE48, 0x4A642CF0, 0xE699DA8B},
            {0x1CC91AA5, 0x2DB2BC78, 0x6278FFB9, 0xEC6A13AD},
            {0xABE5BE21, 0xB6C0D3D7, 0xC892777A},
            {0x34961F54, 0x42B7BB97, 0x4C44117A, 0x68023A01, 0x69EB4CC8, 0x76ED57D7, 0x8A5871F3, 0xC883EE49, 0xD2CEE423, 0xF3F1E073},
            {0x12706346, 0x401EBFBE},
        },
        variants={
            {id=0x38065D83, grip={0.1174,0.0503,0.0345,-1.2320,-2.5492,-2.5596}, mods={
                0xF03F917D, 0x06CACFFE, 0x12706346, 0xCD059395, 0x3D6BDF66, 0x4A642CF0, 0xADCAFAFA,
                0x9B4BD939, 0xC892777A,
            }},
            {id=0x555E2464, grip={0.1173,0.0508,0.0347,-1.2281,-2.5608,-2.5645}, mods={
                0x9B4BD939, 0xF03F917D, 0x06CACFFE, 0x12706346, 0xCD059395, 0x3D6BDF66, 0xC892777A,
                0x1878BE48, 0x813A00C0,
            }},
            {id=0x71500633, grip={0.1174,0.0507,0.0344,-1.2278,-2.5612,-2.5648}, mods={
                0x9B4BD939, 0xF03F917D, 0x06CACFFE, 0x136B939B, 0x12706346, 0x1878BE48, 0xCD059395,
                0x048E8369,
            }},
            {id=0x71CE2F14, grip={0.1173,0.0509,0.0345,-1.2271,-2.5655,-2.5668}, mods={
                0xF03F917D, 0x06CACFFE, 0x12706346, 0xCD059395, 0x3D6BDF66, 0xE699DA8B, 0x9B4BD939,
                0xB0EC301E, 0x8A5871F3, 0xEC6A13AD,
            }},
            {id=0x7334A196, grip={0.1173,0.0512,0.0342,-1.2261,-2.5691,-2.5680}, mods={
                0xF03F917D, 0x06CACFFE, 0x12706346, 0xCD059395, 0x8DF9C969, 0x3D6BDF66, 0xDA0E37F8,
                0x1878BE48,
            }},
            {id=0x9B775A81, grip={0.1173,0.0509,0.0342,-1.2277,-2.5622,-2.5653}, mods={
                0x9B4BD939, 0xF03F917D, 0x06CACFFE, 0x136B939B, 0x12706346, 0x1878BE48, 0xCD059395,
                0x01C17DCF,
            }},
        },
    },
    [0x29EB8AE0]={
        slots={
            {0x32EF59A2, 0x9A0B13E5, 0x9E79D775, 0xD7F54100},
            {0x51D00B43, 0x9FADA6FD},
            {0x51D3A2E9, 0x64572C77, 0x9D09B5D0, 0xF953C2DB},
            {0x04D04F68, 0x138EECE5},
            {0x2C987931, 0xBC5BAAD3},
            {0x44D1492F, 0xFDD6DB0F},
            {0x2A0726BC, 0xF7BA4217},
            {0x4F279F29, 0x5D6D3BB4, 0x68959A87, 0x926A6E30},
            {0x03BEC53F, 0x896CEA4D},
        },
        variants={
            {id=0x51D3A2E9, grip={0.1532,0.0504,0.0463,-1.1167,-2.4237,-2.4213}, mods={
                0x138EECE5, 0x53AEE98B, 0x2C987931, 0x29967947, 0xFDD6DB0F, 0x896CEA4D, 0x38326DF1,
                0x9FADA6FD, 0x2A0726BC, 0x926A6E30, 0xD7F54100,
            }},
            {id=0x64572C77, grip={0.1532,0.0502,0.0461,-1.1167,-2.4235,-2.4212}, mods={
                0x138EECE5, 0x53AEE98B, 0x29967947, 0x38326DF1, 0xFDD6DB0F, 0x51D00B43, 0x03BEC53F,
                0x2C987931, 0x32EF59A2,
            }},
            {id=0x9D09B5D0, grip={0.1533,0.0501,0.0459,-1.1167,-2.4233,-2.4211}, mods={
                0x138EECE5, 0x53AEE98B, 0x2C987931, 0x29967947, 0xFDD6DB0F, 0x896CEA4D, 0x38326DF1,
                0x9FADA6FD, 0x68959A87, 0x9E79D775,
            }},
        },
    },
    [0x362C337E]={
        slots={
            {0x245634F2, 0x6C02DA1F, 0x7FB10CC7, 0xA9E4615A, 0xFDD8B912},
            {0x5987EB56, 0x8E5FDF83},
            {0x026F10C5, 0x599A84FE, 0xC4EEF685, 0xF823D5F4},
            {0x505E4B62, 0xEEC89F67},
            {0x3C7FCAB1, 0x5F5BC59F, 0x94A6BC7F},
            {0x42B2465F, 0x50C0E27C, 0x9377E92E, 0xA95914E4, 0xAA86174A, 0xB7F4B227},
            {0xBC8A0EEE, 0xEE48726A},
            {0x67D95084, 0x798CF3EB},
            {0x03B35814, 0x2AE4A682},
            {0x629F205A, 0xD9E83DC4},
        },
        variants={
            {id=0x026F10C5, grip={0.0963,0.0229,0.0357,-1.2738,-2.1580,-2.2517}, mods={
                0x505E4B62, 0x3C7FCAB1, 0x629F205A, 0x8E5FDF83, 0x03B35814, 0x798CF3EB, 0xEE48726A,
                0xA9E4615A,
            }},
            {id=0x599A84FE, grip={0.1008,0.0222,0.0384,-1.1166,-2.4235,-2.4213}, mods={
                0x3C7FCAB1, 0xD9E83DC4, 0x03B35814, 0xEE48726A, 0x5987EB56, 0x798CF3EB, 0x245634F2,
                0xEEC89F67,
            }},
            {id=0xF823D5F4, grip={0.1007,0.0225,0.0390,-1.1166,-2.4235,-2.4212}, mods={ -- ES9 Quarter Mile
                0xD9E83DC4, 0x5987EB56, 0x505E4B62, 0x6C02DA1F, 0x798CF3EB, 0xEE48726A, 0x2AE4A682,
                0x3C7FCAB1, 0x42B2465F,
            }},
        },
    },
    [0x3B209582]={
        slots={
            {0xA67FB861, 0xC7F245C4},
            {0x545A541E, 0x66CC463E, 0xCD01394C},
            {0x0BFAB262, 0x21C5830F, 0x75C8891D},
            {0x65CA1937, 0x750E4D52, 0x75A216EE, 0x998F165B, 0xA844B3C6, 0xE7B0FB0A},
            {0x297672F9, 0xC63E209B},
            {0x05FBDEFF, 0x0F8913C2, 0x33780F52, 0x85E75ED4, 0xBAB3BC99, 0xC231D23C, 0xC876581E, 0xD109EFEC, 0xD7287582, 0xD915F0C2, 0xEEE71C64},
        },
        variants={
            {id=0x0BFAB262, grip={0.0992,0.0349,0.0388,-1.2526,-2.6299,-2.6461}, mods={
                0x94D17B46, 0x442D530E, 0xF8463D1C, 0x545A541E, 0xB37607A3, 0xC231D23C, 0xC63E209B,
                0x75A216EE, 0xC7F245C4,
            }},
            {id=0x21C5830F, grip={0.0995,0.0355,0.0385,-1.2455,-2.6509,-2.6545}, mods={
                0x442D530E, 0xF8463D1C, 0x545A541E, 0xB37607A3, 0x94D17B46, 0x297672F9, 0x0F8913C2,
                0x998F165B, 0xACC192B1, 0xA67FB861,
            }},
        },
    },
    [0x40C2BFB8]={
        slots={
            {0x359D99A9, 0x4B473ED7, 0x8AAC039D, 0xBAD1C2DD},
            {0x3761EB13, 0xA286D3BA},
            {0x2AEE21D2, 0x58B67D62},
            {0x57AD4056, 0x844EDC1B, 0xB299B8B0, 0xC83C63F5, 0xD9FC4296},
            {0x3817BC35, 0x64A178F1},
        },
        variants={
            {id=0x3761EB13, grip={0.1187,0.0489,0.0360,-1.2737,-2.1587,-2.2522}, mods={
                0x2AEE21D2, 0x6FF713CD, 0xC83C63F5, 0x3817BC35, 0xE32C96E1, 0x359D99A9,
            }},
        },
    },
    [0x42A2194A]={
        slots={
            {0x3EDE84A7, 0x62B9607B},
            {0x22B49BD0, 0x53371ED1, 0x879291FC},
            {0x169D84B4, 0x644E96CB, 0x7149C682, 0x9745D31D},
            {0x114BDF5F, 0x1F847BD0, 0x4194B149, 0x4E07CA2F},
            {0x714B5153, 0xA0D56963, 0xF85866C0},
            {0x3CFF68A3, 0x61691D5A, 0x7DE6435A, 0xC2ECAAD7},
            {0x0A128596, 0x0C13DBD0, 0x76863305, 0x8F2F8FAE, 0xBE509DBD, 0xBEF9001E, 0xC392CCED, 0xE02B8400, 0xE5B92291, 0xEE8220AD, 0xF0C0E3AD},
            {0x49E0C731, 0x4B9D4AA6, 0x573761DA},
        },
        variants={
            {id=0x53371ED1, mods={
                0x522C1F88, 0xE961E031, 0xF70BEED4, 0xE5283E1E, 0x7149C682, 0x4B9D4AA6, 0x4194B149,
                0x0A128596, 0x714B5153, 0x61691D5A, 0x62B9607B, 0x4CCBD616,
            }},
            {id=0x879291FC, mods={
                0x644E96CB, 0x522C1F88, 0xE961E031, 0x714B5153, 0x4CCBD616, 0xE5283E1E, 0x114BDF5F,
                0x76863305, 0x49E0C731, 0x3EDE84A7, 0xC2ECAAD7,
            }},
        },
    },
    [0x5875B5DC]={
        slots={
            {0x07D4FEF1, 0x14E9C636, 0x3F55D94B, 0x65C5E0DF, 0x68394D1E, 0x7860ED6D, 0x9670298B, 0x9A3CD686, 0xAB1B5FAD, 0xACAF1608, 0xBD1876DB, 0xC2C72B25, 0xCE547FFC, 0xEDB0EB67, 0xFF30C879},
            {0x5FF0D82F, 0x8A9E6FF7},
            {0x4E1CCD51, 0x520E3438, 0x64C5A615, 0x818F19BC, 0x8926A49B, 0x97E22C2F, 0xC8DB537A},
            {0x1F1E807F, 0x55E4EE0B},
            {0x14A423CE, 0x82896332, 0x8E1FB9A2, 0xC341B5D9},
            {0x185FCFDA, 0x4CDD20B8, 0xA789560F, 0xDE1ADB51, 0xE8E1F0DF, 0xFA359386},
            {0x00F483A4, 0x08EDAA1F, 0x3FB2591A, 0x4D521C5E, 0x51E8FD87},
            {0x1E2CD4CE, 0x2C5F7133},
            {0xEF4D4D55, 0xFD17E8EA},
            {0x3BFF743D, 0xDAB26DD0},
        },
        variants={
            {id=0x64C5A615, grip={0.1329,0.0221,0.0495,-1.1166,-2.4232,-2.4213}, mods={
                0xEF4D4D55, 0x55E4EE0B, 0x1E2CD4CE, 0x8A9E6FF7, 0xE8E1F0DF, 0x51E8FD87, 0x82896332,
                0x07D4FEF1, 0xDAB26DD0,
            }},
        },
    },
    [0x5EA6E528]={
        slots={
            {0x0B6731B0, 0xAC7CE0CE, 0xAD3AA4EE, 0xB1DC101D},
            {0x242BE9F9, 0x29FE1666, 0x33572918},
            {0x0A9F3C6B, 0x2734929A, 0x7AC01354, 0xC40F3EC4, 0xE3124708},
            {0xDD72BC5B, 0xFA88DB8A},
            {0x04069870, 0x1AC7C5F2, 0x8FF858A5, 0xA1BAFC2A, 0xDDF4344B},
            {0x63D01389, 0x8B1FC4EC, 0x8EF369CF, 0xC7588786},
            {0x0D7B4FFD, 0x63052D27, 0x9CFB47DA, 0xBB392B7A, 0xC703F56B, 0xCF6DACBE, 0xD9BAC15C, 0xE4A12839, 0xF6E2CCBC},
            {0x0AFD1EBB, 0xE7C6E159},
        },
        variants={
            {id=0x0A9F3C6B, mods={
                0xFA88DB8A, 0x391E558F, 0x2675CBCE, 0x242BE9F9, 0xB4331DCE, 0x8B1FC4EC, 0xB6F760C8,
                0xE4A12839, 0x0AFD1EBB, 0x36D3FBC8, 0x0B6731B0,
            }},
            {id=0x2734929A, mods={
                0x2675CBCE, 0xB4331DCE, 0xB6F760C8, 0x0AFD1EBB, 0x29FE1666, 0xDD72BC5B, 0x391E558F,
                0x36D3FBC8, 0xB1DC101D, 0x63D01389, 0x04069870,
            }},
            {id=0x7AC01354, mods={
                0xDD72BC5B, 0x391E558F, 0x2675CBCE, 0x0AFD1EBB, 0x29FE1666, 0x36D3FBC8, 0xB4331DCE,
                0x63052D27, 0xB6F760C8, 0x8EF369CF, 0xAD3AA4EE, 0x04069870,
            }},
            {id=0xC40F3EC4, mods={
                0x391E558F, 0x2675CBCE, 0xE7C6E159, 0x36D3FBC8, 0xB4331DCE, 0xB6F760C8, 0xDD72BC5B,
                0x33572918, 0xAC7CE0CE,
            }},
        },
    },
    [0x63701876]={
        slots={
            {0x061AA481, 0x2A918E90, 0x52F84DF0, 0x5DDA83F0, 0x60DDAD06, 0x637628B1, 0x71CF4563, 0x88A07490, 0x91C2CCB8, 0xA0B31DEE, 0xA69798CB, 0xF6A3DB44},
            {0x2F54897F, 0xF1EEF8F5},
            {0x0094BE96, 0x017F9FED, 0x3CA840BD, 0x5A297B68, 0x70C4D65D, 0x95587C52, 0x95CE7B6C, 0xA8151FF9, 0xDA248785, 0xE60B1C1F},
            {0x4EB1A5DF, 0x5BEE4058},
            {0x08AC41C7, 0x2F68482C, 0x6F27DDD5},
            {0x847EABEB, 0x8CFF983E, 0x9B92B564, 0xBADA9982},
            {0x669A40E5, 0x79C256CF, 0x895DF602, 0xEB644A7B},
            {0xC08D9253, 0xD2E336FE},
            {0x49EEA88B, 0x9BA8CBFE},
            {0xA500EB8E, 0xE5C06049},
        },
        variants={
            {id=0x0094BE96, grip={0.1440,0.0202,0.0531,-1.1166,-2.4234,-2.4214}, mods={
                0x5BEE4058, 0x08AC41C7, 0x49EEA88B, 0xD2E336FE, 0x2F54897F, 0xE5C06049, 0x8CFF983E,
                0x061AA481,
            }},
            {id=0x017F9FED, grip={0.1438,0.0206,0.0537,-1.1166,-2.4232,-2.4213}, mods={
                0x5BEE4058, 0x49EEA88B, 0x08AC41C7, 0x9B92B564, 0xA500EB8E, 0xC08D9253, 0xF1EEF8F5,
                0xA69798CB,
            }},
            {id=0x5A297B68, grip={0.1438,0.0203,0.0537,-1.1166,-2.4234,-2.4214}, mods={
                0x5BEE4058, 0x49EEA88B, 0x08AC41C7, 0x9B92B564, 0xA500EB8E, 0xC08D9253, 0xF1EEF8F5,
                0x5DDA83F0,
            }},
            {id=0x70C4D65D, grip={0.1438,0.0206,0.0536,-1.1167,-2.4233,-2.4211}, mods={
                0x9BA8CBFE, 0x08AC41C7, 0x8CFF983E, 0x2F54897F, 0xD2E336FE, 0x4EB1A5DF, 0x88A07490,
                0xE5C06049, 0x895DF602,
            }},
            {id=0x95587C52, grip={0.1438,0.0206,0.0537,-1.1167,-2.4231,-2.4209}, mods={
                0x08AC41C7, 0x5BEE4058, 0x49EEA88B, 0xC08D9253, 0xF1EEF8F5, 0x9B92B564, 0xA500EB8E,
                0xF6A3DB44,
            }},
            {id=0x95CE7B6C, grip={0.1437,0.0205,0.0540,-1.1166,-2.4233,-2.4215}, mods={
                0x5BEE4058, 0x49EEA88B, 0x08AC41C7, 0x8CFF983E, 0xA500EB8E, 0xC08D9253, 0xF1EEF8F5,
                0x637628B1,
            }},
            {id=0xA8151FF9, grip={0.1438,0.0205,0.0539,-1.1166,-2.4235,-2.4212}, mods={
                0x5BEE4058, 0x49EEA88B, 0x08AC41C7, 0x9B92B564, 0xA500EB8E, 0xC08D9253, 0xF1EEF8F5,
                0x71CF4563,
            }},
            {id=0xDA248785, grip={0.1438,0.0205,0.0537,-1.1167,-2.4231,-2.4212}, mods={
                0x08AC41C7, 0x49EEA88B, 0xE5C06049, 0xC08D9253, 0x5BEE4058, 0x2F54897F, 0x2A918E90,
                0x9B92B564,
            }},
            {id=0xE60B1C1F, grip={0.1438,0.0207,0.0538,-1.1166,-2.4233,-2.4213}, mods={
                0x5BEE4058, 0x49EEA88B, 0x08AC41C7, 0x9B92B564, 0xA500EB8E, 0xC08D9253, 0xF1EEF8F5,
                0x91C2CCB8,
            }},
        },
    },
    [0x63900E61]={
        slots={
            {0x0046D95B, 0x817C830D, 0x95C2F350, 0xA440DF9C},
            {0x1FFF4D15, 0x56D31B70, 0xBCD9891E},
            {0x41BE9AC7, 0xDB385B42, 0xFBB67209},
            {0x055ADE9A, 0x0D580EB6, 0x1333EDDF, 0x33ABBB3F, 0x3B05EA11, 0x42D80DBA, 0x495A2906, 0x67479599, 0x74EE30E6, 0x7E669066, 0x8FDC54D3, 0xB0AC74F1},
            {0x2337EDD4, 0x75959292, 0x83F568A2, 0xF6F7D441},
            {0x6F9BD0BC, 0x7BD095F6},
        },
        variants={
            {id=0x1FFF4D15, grip={0.1280,0.0562,0.0365,-1.2737,-2.1583,-2.2518}, mods={
                0x3D1F543F, 0x41BE9AC7, 0x75959292, 0x3E5DE90C, 0x6F9BD0BC, 0x74EE30E6, 0x6761281D,
                0x0046D95B,
            }},
            {id=0x56D31B70, grip={0.1279,0.0564,0.0368,-1.2737,-2.1588,-2.2522}, mods={
                0x3D1F543F, 0xFBB67209, 0x75959292, 0x6F9BD0BC, 0x6761281D, 0xA440DF9C,
            }},
        },
    },
    [0x817F229B]={
        slots={
            {0x18270C44, 0x38F20CC9, 0x4220EC54, 0x803D21A7, 0xE4FC47B9},
            {0xE95F8EBE, 0xF88A2D13},
            {0x37997652, 0x4C727943, 0xF7D3F9B2, 0xFFB3151D},
            {0x49162828, 0xD2F842E1, 0xF2580644},
            {0x489B0DE0, 0x5D73B76B},
            {0x409C5E6D, 0xB06B0820},
        },
        variants={
            {id=0x4C727943, grip={0.1160,0.0588,0.0321,-1.2212,-2.7549,-2.7273}, mods={
                0x337A2262, 0xB3D32870, 0x4B1E4104, 0xE95F8EBE, 0x5D73B76B, 0xC81450E7, 0xD2F842E1,
                0x803D21A7,
            }},
            {id=0xF7D3F9B2, grip={0.1158,0.0589,0.0321,-1.2219,-2.7538,-2.7257}, mods={
                0xF88A2D13, 0x337A2262, 0xB3D32870, 0x4B1E4104, 0xD2F842E1, 0x5D73B76B, 0xB06B0820,
                0xC81450E7, 0xE4FC47B9,
            }},
            {id=0xFFB3151D, grip={0.1170,0.0588,0.0317,-1.1585,-2.7257,-2.7046}, mods={
                0x337A2262, 0xB3D32870, 0x4B1E4104, 0x5D73B76B, 0xF88A2D13, 0xB06B0820, 0x4220EC54,
                0x49162828,
            }},
        },
    },
    [0x9B877501]={
        slots={
            {0x09C8847C, 0x4E2186BA, 0x59A1259B, 0xA335FEDB},
            {0x1D930FCF, 0x899B9E02},
            {0x6856D78E, 0x7CBC35A1, 0x9DA186B7, 0xE0FB4976},
            {0x16C7752B, 0x6A8AF0CD, 0xDEC7852C, 0xF3A382F8},
            {0xAAAA9AF9, 0xF111BDC7, 0xFA3C2134},
            {0xA093831E, 0xACA8E4DF, 0xB1907884, 0xBB150CD0},
            {0x9C85ADA2, 0xD28899AB},
            {0x2DA5864A, 0x745E93B7, 0x91E5CEC5, 0x935A2D71, 0xE08CC7D5, 0xEE1562E6},
            {0x43ADD3E3, 0x4B37022E, 0x5ED6296C, 0x6372841F, 0x7579A82D, 0x7DCDE75B, 0xB3024837, 0xC94CF542, 0xE50A1916, 0xE67F1983, 0xF434376A},
            {0x44EC8F8D, 0x4E61A277},
            {0x2457D75E, 0xFF378D1E},
        },
        variants={
            {id=0x6856D78E, mods={
                0x4E2D2C4C, 0xD8153D4C, 0xC29F75CD, 0xBBD88CDB, 0x899B9E02, 0xFF378D1E, 0xF111BDC7,
                0xEE1562E6, 0x44EC8F8D, 0x5ED6296C, 0xA093831E, 0xDEC7852C, 0xA335FEDB,
            }},
            {id=0x9DA186B7, mods={
                0x4E2D2C4C, 0xD8153D4C, 0xC29F75CD, 0xFF378D1E, 0xFA3C2134, 0x899B9E02, 0xD28899AB,
                0xACA8E4DF, 0xBBD88CDB, 0xF434376A, 0x4E2186BA, 0x44EC8F8D,
            }},
            {id=0xE0FB4976, mods={
                0x4E2D2C4C, 0xD8153D4C, 0xC29F75CD, 0x4E61A277, 0xBBD88CDB, 0x7DCDE75B, 0xF111BDC7,
                0xB1907884, 0xFF378D1E, 0x899B9E02, 0x59A1259B,
            }},
        },
    },
    [0x9FCAD864]={
        slots={
            {0x2A97D204, 0xAE0A170A, 0xDEF4729C, 0xEB292F98},
            {0x1F865C42, 0xBA4691C4},
            {0x20F85842, 0xB20F551E, 0xFA45F3CF},
            {0x2140E992, 0xAEFA0506},
            {0x54B980CF, 0x5C94611C, 0xD1E4AFC3},
            {0xD87983C7, 0xE9B02634},
            {0x2CFFE32A, 0x4A8B0948, 0x732A8F72, 0xBCE722EE, 0xBD2C032C, 0xCE7CC619},
            {0x2A496CE7, 0x7BD36CBA, 0xB88E0972, 0xC18F7831},
            {0x0D116D3D, 0xBA33C783},
            {0x4B27E3B3, 0x5C76B3AD},
        },
        variants={
            {id=0x20F85842, grip={0.1074,0.0282,0.0408,-1.1166,-2.4234,-2.4216}, mods={
                0xAEFA0506, 0x9C0B07AD, 0x54B980CF, 0x4B27E3B3, 0xBA33C783, 0x1F865C42, 0x2A496CE7,
                0xDEF4729C,
            }},
            {id=0xFA45F3CF, grip={0.1074,0.0280,0.0408,-1.1167,-2.4235,-2.4214}, mods={
                0xAEFA0506, 0x9C0B07AD, 0xBA33C783, 0x1F865C42, 0xD87983C7, 0xD1E4AFC3, 0x2CAB0800,
                0x4A8B0948, 0x5C76B3AD, 0xC18F7831, 0x2A97D204,
            }},
        },
    },
    [0xA0F6D6A7]={
        slots={
            {0x0133DA75, 0x014180B5, 0x2B5F3912, 0x71CD09C9, 0x985CEE32, 0xB071D760, 0xD327DFC1, 0xF5DEC613},
            {0x6A89A4D9, 0xBB6217A4},
            {0x3A6BBCFC, 0x4B76ED28, 0xB1AC303B, 0xB4728725, 0xE467D276, 0xF71DD6DE},
            {0xA73204B2, 0xD8D1A801},
            {0xD65EEC71, 0xFA32DEC2},
            {0x510E465F, 0x80D5437C, 0xBDE03D91, 0xCBAAD926, 0xFAC599CF},
            {0x37290385, 0x4802A538, 0x801F8162, 0xB652EDC8},
            {0x007CC8A4, 0xB389BA23, 0xF02B3285, 0xF1E22B6F},
            {0x2367DC88, 0x42259A07, 0x7A440A47, 0x8BBDAD3A, 0x9DD9D172, 0xB02075FF},
            {0x2D2BE48E, 0x8D410361},
        },
        variants={
            {id=0x3A6BBCFC, grip={0.1337,0.0477,0.0406,-1.1167,-2.4232,-2.4210}, mods={
                0xA73204B2, 0x36D1DBA0, 0xFA32DEC2, 0x007CC8A4, 0x2D2BE48E, 0x6A89A4D9, 0x9DD9D172,
                0x014180B5,
            }},
            {id=0x4B76ED28, grip={0.1338,0.0476,0.0402,-1.1166,-2.4233,-2.4215}, mods={
                0xA73204B2, 0x36D1DBA0, 0xFA32DEC2, 0x007CC8A4, 0x6A89A4D9, 0x42259A07, 0x37290385,
                0x985CEE32, 0x8D410361,
            }},
            {id=0xB1AC303B, grip={0.1338,0.0476,0.0403,-1.1166,-2.4234,-2.4212}, mods={
                0xA73204B2, 0x36D1DBA0, 0xFA32DEC2, 0x007CC8A4, 0x2367DC88, 0x8D410361, 0x6A89A4D9,
                0x0133DA75, 0x510E465F,
            }},
            {id=0xE467D276, grip={0.1337,0.0477,0.0404,-1.1166,-2.4233,-2.4213}, mods={
                0xA73204B2, 0x36D1DBA0, 0xFA32DEC2, 0x007CC8A4, 0x2D2BE48E, 0x6A89A4D9, 0xB652EDC8,
                0x42259A07, 0xF5DEC613,
            }},
            {id=0xF71DD6DE, grip={0.1337,0.0477,0.0407,-1.1167,-2.4233,-2.4214}, mods={
                0x36D1DBA0, 0xA73204B2, 0x6A89A4D9, 0xFA32DEC2, 0x8BBDAD3A, 0x2D2BE48E, 0x007CC8A4,
                0xB071D760,
            }},
        },
    },
    [0xA96D4140]={
        slots={
            {0x4F5A794B, 0x7548C92C, 0xBFF60359},
            {0x4B9FC780, 0xCFE4614A, 0xD964B0E1},
            {0x25D19ECB, 0x4EFA14F8, 0x91A7607C},
            {0x0305A9C6, 0x03D56A68, 0x129787EC, 0x20432343, 0x2ACCDB99, 0x2AF93232, 0x2FC5EE7B, 0x3E8E8C0C, 0xA5AFD0E1, 0xCB378A7C, 0xDD622ED1, 0xEA4D9BEE},
            {0x464AC00A, 0x5DB7DDD0},
        },
        variants={
            {id=0x4B9FC780, grip={0.1248,0.0476,0.0376,-1.2738,-2.1586,-2.2516}, mods={
                0x7888DD44, 0x464AC00A, 0x294483DD, 0x87BE46D8, 0x4EFA14F8, 0x4F5A794B,
            }},
            {id=0xCFE4614A, grip={0.1247,0.0476,0.0377,-1.2737,-2.1585,-2.2518}, mods={
                0x7888DD44, 0x25D19ECB, 0x5DB7DDD0, 0xEA4D9BEE, 0x294483DD, 0x87BE46D8, 0xBFF60359,
            }},
        },
    },
    [0xB0942FB7]={
        slots={
            {0x0C921DF5, 0x1908E3F8, 0x56A5AB09, 0xC5B928C8, 0xEA33B33B},
            {0x7345A6A8, 0x858ECB3A},
            {0x24708D4A, 0x7DDB40FE, 0xB45B016E, 0xD6587A06, 0xDD6A1FB3, 0xE7A27CDF},
            {0x33369E6D, 0x3B07612A, 0x53F4B29C},
            {0x12D2EDE0, 0x3899B971, 0x977DDC41, 0xC1C930D7},
            {0x402460CA, 0xA2B46489, 0xDBEF5706},
            {0x5D8CBB9C, 0x98063D05},
        },
        variants={
            {id=0x24708D4A, grip={0.1330,0.0653,0.0364,-1.2737,-2.1584,-2.2517}, mods={
                0x6488CCEA, 0x98063D05, 0x7345A6A8, 0xDBEF5706, 0xC5B928C8, 0x33369E6D,
            }},
            {id=0xB45B016E, grip={0.1331,0.0654,0.0361,-1.2738,-2.1582,-2.2514}, mods={
                0x6488CCEA, 0x3B07612A, 0x98063D05, 0xDBEF5706, 0x7345A6A8, 0xEA33B33B,
            }},
            {id=0xD6587A06, grip={0.1331,0.0654,0.0360,-1.2736,-2.1589,-2.2520}, mods={
                0x6488CCEA, 0x3B07612A, 0x98063D05, 0x7345A6A8, 0xDBEF5706, 0x0C921DF5,
            }},
            {id=0xDD6A1FB3, grip={0.1332,0.0655,0.0359,-1.2737,-2.1588,-2.2521}, mods={
                0x6488CCEA, 0x7345A6A8, 0x5D8CBB9C, 0x53F4B29C, 0xA2B46489, 0x56A5AB09,
            }},
            {id=0xE7A27CDF, grip={0.1330,0.0655,0.0364,-1.2737,-2.1584,-2.2518}, mods={
                0x6488CCEA, 0x7345A6A8, 0x53F4B29C, 0xA2B46489, 0x98063D05, 0x12D2EDE0, 0x1908E3F8,
            }},
        },
    },
    [0xB46F4EFE]={
        slots={
            {0x5987EB56, 0x8E5FDF83},
            {0xAB657CD9, 0xDA862409},
            {0x505E4B62, 0xEEC89F67},
            {0x3C7FCAB1, 0x5F5BC59F, 0x94A6BC7F},
            {0x42B2465F, 0x50C0E27C, 0x9377E92E, 0xA95914E4, 0xAA86174A, 0xB7F4B227},
            {0xBC8A0EEE, 0xEE48726A},
            {0x67D95084, 0x798CF3EB},
            {0x629F205A, 0xD9E83DC4},
        },
        variants={
            {id=0xAB657CD9, grip={0.1006,0.0226,0.0392,-1.1167,-2.4231,-2.4212}, mods={
                0xB9B8643E, 0x505E4B62, 0x2AE4A682, 0xEE48726A, 0x629F205A, 0x67D95084, 0x8E5FDF83,
                0xAA86174A, 0x5F5BC59F, 0x515941C2,
            }},
        },
    },
    [0xEDDA1BF8]={
        slots={
            {0x59A1259B, 0x61ADEDE8, 0xEADEF23C},
            {0x1D930FCF, 0x899B9E02},
            {0x7D2C4648, 0xE2E00556},
            {0xAAAA9AF9, 0xF111BDC7, 0xFA3C2134},
            {0xA093831E, 0xB1907884, 0xBB150CD0, 0xDEEA4961},
            {0x2DA5864A, 0x745E93B7, 0x91E5CEC5, 0x935A2D71, 0xE08CC7D5, 0xEE1562E6},
            {0x43ADD3E3, 0x4B37022E, 0x5ED6296C, 0x6372841F, 0x7579A82D, 0x7DCDE75B, 0xB3024837, 0xC94CF542, 0xE50A1916, 0xE67F1983, 0xF434376A},
            {0x44EC8F8D, 0x4E61A277},
            {0xDB9CC5E9, 0xE8F5609A},
        },
        variants={
            {id=0xE2E00556, mods={
                0x1AE3C596, 0xD8153D4C, 0xC29F75CD, 0xE8F5609A, 0xDEEA4961, 0x899B9E02, 0xF111BDC7,
                0x935A2D71, 0x44EC8F8D, 0xC94CF542, 0xEADEF23C, 0xBBD88CDB,
            }},
        },
    },
}
