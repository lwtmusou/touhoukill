<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN" sourcelanguage="en">
<context>
    <name>AITest</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="124"/>
        <source>Cannot open file: %1</source>
        <translation>无法打开文件：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="134"/>
        <source>JSON parse failed (byte %1): %2</source>
        <translation>JSON 解析失败（第 %1 字节）：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="139"/>
        <source>The root node must be an object</source>
        <translation>根节点必须是对象</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="157"/>
        <source>seats must not be empty</source>
        <translation>seats 不能为空</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="162"/>
        <source>seats allows at most 10 entries (currently %1)</source>
        <translation>seats 最多 10 个（当前 %1）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="172"/>
        <source>Seat %1 is not an object</source>
        <translation>第 %1 座不是对象</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="182"/>
        <source>Seat %1: controller must be ai / human</source>
        <translation>第 %1 座 controller 只能是 ai / human</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="186"/>
        <source>Seat %1: general does not exist: %2</source>
        <translation>第 %1 座武将不存在：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="190"/>
        <source>Seat %1: deputy general does not exist: %2</source>
        <translation>第 %1 座副将不存在：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="190"/>
        <source>Seat %1: the two preset generals are the same: %2</source>
        <translation>第 %1 席：预设的两名武将相同：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="238"/>
        <source>Seat %1: at most 3 X (extra general cards), currently %2</source>
        <translation>第 %1 座 X（额外武将牌）最多 3 张（当前 %2）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="258"/>
        <source>Seat %1: mark card "%2" needs at least one card</source>
        <translation>第 %1 座的标记牌「%2」至少要有一张牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="274"/>
        <source>Seat %1: mark "%2" is not a mark the game knows</source>
        <translation>第 %1 座的标记「%2」不是游戏内已有的标记</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="284"/>
        <source>Seat %1: mark card "%2" is not a pile used by existing skills</source>
        <translation>第 %1 座的标记牌「%2」不是现有技能用过的牌堆</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="292"/>
        <source>Seat %1: mark card "%2" count must be greater than 0</source>
        <translation>第 %1 座的标记牌「%2」张数必须大于 0</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="298"/>
        <source>Seat %1: mark cards contain cards the draw pile does not have: %2</source>
        <translation>第 %1 座的标记牌里有牌堆中不存在的牌：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="301"/>
        <source>Seat %1: mark card "%2" allows at most %3 cards, %4 configured</source>
        <translation>第 %1 座的标记牌「%2」最多 %3 张，配置了 %4 张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="308"/>
        <source>Seat %1: general in x does not exist: %2</source>
        <translation>第 %1 座 x 里的武将不存在：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="316"/>
        <source>Seat %1: %2 hand cards specified, more than the total of %3</source>
        <translation>第 %1 座手牌指定了 %2 张，超过总张数 %3</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="324"/>
        <source>Seat %1: hand contains cards the draw pile does not have: %2</source>
        <translation>第 %1 座手牌里有牌堆中不存在的牌：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="326"/>
        <source>Seat %1: hand card "%2" allows at most %3, %4 configured</source>
        <translation>第 %1 座手牌「%2」最多 %3 张，配置了 %4 张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="334"/>
        <source>Seat %1: equip area contains cards the draw pile does not have: %2</source>
        <translation>第 %1 座装备区里有牌堆中不存在的牌：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="339"/>
        <source>Seat %1: "%2" in the equip area is not an equip card</source>
        <translation>第 %1 座装备区里的「%2」不是装备牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="341"/>
        <source>Seat %1: more than one card in the same equip slot</source>
        <translation>第 %1 座同一个装备位放了多张牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="351"/>
        <source>Seat %1: judge area contains cards the draw pile does not have: %2</source>
        <translation>第 %1 座判定区里有牌堆中不存在的牌：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="357"/>
        <source>Seat %1: "%2" in the judge area is not a delayed trick; say which one it is treated as</source>
        <translation>第 %1 座判定区的「%2」不是延时锦囊，需要指定它被视为哪一种</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="363"/>
        <source>Seat %1: the judge area cannot hold two delayed tricks of the same name: %2</source>
        <translation>第 %1 座判定区不能有同名的延时锦囊：%2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="380"/>
        <source>"%1" appears in both %2 and %3: one card may be placed only once</source>
        <translation>「%1」同时出现在 %2 与 %3：同一张牌只能摆一处</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="388"/>
        <source>Seat %1</source>
        <translation>第 %1 座</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="390"/>
        <source>hand</source>
        <translation>手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="392"/>
        <source>equip area</source>
        <translation>装备区</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="394"/>
        <source>judge area</source>
        <translation>判定区</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="400"/>
        <source>mark card "%1"</source>
        <translation>标记牌「%1」</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="409"/>
        <source>Unknown game mode: %1</source>
        <translation>未知的游戏模式：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="411"/>
        <source>Mode %1 needs %2 players, the scene has %3 seats</source>
        <translation>模式 %1 需要 %2 名玩家，当前配置是 %3 座</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="438"/>
        <source>Seat %1 %2</source>
        <translation>%1号 %2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="440"/>
        <source>Player</source>
        <translation>玩家</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="441"/>
        <source>Bot</source>
        <translation>机器人</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="443"/>
        <source> / %1</source>
        <translation>·%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="446"/>
        <source>%1, %2 seats, %3, seed %4, generals %5</source>
        <translation>%1，%2 座，%3，种子 %4，武将 %5</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="449"/>
        <source>Seats locked</source>
        <translation>座位锁定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="449"/>
        <source>Seats random</source>
        <translation>座位随机</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="379"/>
        <source>drawPileTop: a card needs a name</source>
        <translation>牌堆顶：每张牌都需要有牌名</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="386"/>
        <source>drawPileTop contains cards the draw pile does not have: %1</source>
        <translation>牌堆顶里有牌堆中不存在的牌：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="388"/>
        <source>drawPileTop: "%1" allows at most %2 cards, %3 configured</source>
        <translation>牌堆顶「%1」最多 %2 张，配置了 %3 张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="419"/>
        <source>draw pile top</source>
        <translation>牌堆顶</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="445"/>
        <source>Seat %1: hegemony mode has no seat roles, remove the role field</source>
        <translation>座位 %1：国战模式没有座位身份，请删掉 role 字段</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="456"/>
        <source>Seat %1: role &quot;%2&quot; is not dealt in mode %3</source>
        <translation>座位 %1：%3 模式里没有身份「%2」</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/aitest.cpp" line="464"/>
        <source>Role &quot;%1&quot; allows at most %2 seats in this mode, %3 specified</source>
        <translation>身份「%1」在本模式最多只能有 %2 个座位，当前指定了 %3 个</translation>
    </message>
</context>
<context>
    <name>AITestCardListDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="927"/>
        <source>Card name</source>
        <translation>牌名</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="927"/>
        <source>Suit and rank</source>
        <translation>花色点数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="928"/>
        <source>Treated as delayed trick</source>
        <translation>视为延时锦囊</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="928"/>
        <source>Broken</source>
        <translation>横置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="947"/>
        <source>One card per equip slot; cards ticked "Broken" enter broken, the rest normal.</source>
        <translation>每类装备位只能放一件；勾选「横置」的装备以横置状态进场，其余正常。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="948"/>
        <source>Only one delayed trick of a name may sit in the judge area; each non-delayed card must say which delayed trick it is treated as.</source>
        <translation>判定区里同名的延时锦囊只能有一张；非延时牌要逐张指定被视为哪一种延时锦囊。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="950"/>
        <source>Add cards...</source>
        <translation>添加牌...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="951"/>
        <source>Remove selected</source>
        <translation>删除选中</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="976"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1019"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1245"/>
        <source>Duplicate</source>
        <translation>不能重复</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="977"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1246"/>
        <source>The judge area already has "%1"; only one delayed trick of a name is allowed.</source>
        <translation>判定区里已经有「%1」了，同名延时锦囊只能有一张。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1012"/>
        <source>Cannot apply yet</source>
        <translation>还不能应用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1013"/>
        <source>"%1" is not a delayed trick; remove it, add it again and say which delayed trick it is treated as.</source>
        <translation>「%1」不是延时锦囊，请删除后重新添加，并指定它被视为哪一种。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1020"/>
        <source>The judge area already has "%1".</source>
        <translation>判定区里已经有「%1」了。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1104"/>
        <source>Any</source>
        <translation>任意</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1112"/>
        <source>When ticked, this equip enters broken</source>
        <translation>勾选后这件装备以横置状态进场</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1175"/>
        <source>Convert</source>
        <translation>转化</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1176"/>
        <source>"%1" is treated as which delayed trick:</source>
        <translation>「%1」被视为哪一种延时锦囊：</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1179"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1180"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1196"/>
        <source>Select equip cards</source>
        <translation>选择装备牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1196"/>
        <source>Select judge-area cards</source>
        <translation>选择判定区牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1231"/>
        <source>Equip slot occupied</source>
        <translation>装备位已占用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1232"/>
        <source>The equip slot of "%1" already holds a card; remove it first.</source>
        <translation>「%1」所在的装备位已经有牌了，请先删除。</translation>
    </message>
</context>
<context>
    <name>AITestCardPickDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="458"/>
        <source>Filter by keyword...</source>
        <translation>输入关键字筛选…</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="460"/>
        <source>Cards already used by another seat or area do not appear in the list.</source>
        <translation>已在其它座位或其它区域用掉的牌不会出现在列表里。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="467"/>
        <source>Basic card</source>
        <translation>基本牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="469"/>
        <source>Trick card</source>
        <translation>锦囊牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="471"/>
        <source>Equip card</source>
        <translation>装备牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="475"/>
        <source>Card name</source>
        <translation>牌名</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="475"/>
        <source>Suit</source>
        <translation>花色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="475"/>
        <source>Rank</source>
        <translation>点数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="511"/>
        <source>Add -&gt;</source>
        <translation>添加 →</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="512"/>
        <source>&lt;- Remove</source>
        <translation>← 移除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="513"/>
        <source>Clear</source>
        <translation>清空</translation>
    </message>
</context>
<context>
    <name>AITestDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="219"/>
        <source>Spade</source>
        <translation>黑桃</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="221"/>
        <source>Heart</source>
        <translation>红桃</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="223"/>
        <source>Club</source>
        <translation>梅花</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="225"/>
        <source>Diamond</source>
        <translation>方块</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="271"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="272"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1836"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2101"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1662"/>
        <source>Custom Scenario - Scene Setup</source>
        <translation>自定义剧场 —— 局面配置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1671"/>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1672"/>
        <source>Save as...</source>
        <translation>另存为...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1673"/>
        <source>Import...</source>
        <translation>导入...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1678"/>
        <source>Presets</source>
        <translation>预设方案</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1688"/>
        <source>Seat</source>
        <translation>座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1688"/>
        <source>Control</source>
        <translation>控制</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1688"/>
        <source>General</source>
        <translation>武将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1688"/>
        <source>General 1</source>
        <translation>武将1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1688"/>
        <source>General 2</source>
        <translation>武将2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1688"/>
        <source>Second general, used only in double-general mode. Leave one of the two random and the seat picks it at the start.</source>
        <translation>副将，仅在双将模式下使用。两项留一项为「随机」，开局时由玩家在选将框补选。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1689"/>
        <source>HP / max / min</source>
        <translation>体力 / 上限 / 下限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1689"/>
        <source>Draw / recover turn</source>
        <translation>摸牌 / 恢复轮</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1690"/>
        <source>Hand</source>
        <translation>手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1690"/>
        <source>Equip</source>
        <translation>装备</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1690"/>
        <source>Judge</source>
        <translation>判定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1690"/>
        <source>Marks</source>
        <translation>标记</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1690"/>
        <source>X</source>
        <translation>X</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1716"/>
        <source>Role mode</source>
        <translation>身份局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1717"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2276"/>
        <source>Landlord</source>
        <translation>斗地主</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1718"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2278"/>
        <source>Happy Pair</source>
        <translation>欢乐成双</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1719"/>
        <source>Hegemony</source>
        <translation>国战</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1723"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2823"/>
        <source>%1 players</source>
        <translation>%1 人</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1726"/>
        <source>Add seat</source>
        <translation>增加座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1727"/>
        <source>Remove seat</source>
        <translation>删除座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1728"/>
        <source>Remove the selected seat; without a selection, remove the last one</source>
        <translation>删除选中的座位；没有选中时删除最后一座</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1729"/>
        <source>Move up</source>
        <translation>上移</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1730"/>
        <source>Move down</source>
        <translation>下移</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1731"/>
        <source>Swap the selected seat with the one above</source>
        <translation>把选中的座位和上面一位交换</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1732"/>
        <source>Swap the selected seat with the one below</source>
        <translation>把选中的座位和下面一位交换</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1737"/>
        <source>When locked, random seats and generals are reproduced from this seed</source>
        <translation>锁定后，随机座位与随机武将都按这个种子复现</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1740"/>
        <source>Lock seed</source>
        <translation>锁定种子</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1743"/>
        <source>Lock seats</source>
        <translation>锁定座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1744"/>
        <source>When ticked, the Control column fixes who sits where; otherwise seats are dealt at random</source>
        <translation>勾选后按「控制」列固定人机位置；不勾选则随机分配座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1747"/>
        <source>Mode</source>
        <translation>模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1750"/>
        <source>Player count</source>
        <translation>人数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1764"/>
        <source>Role mode options</source>
        <translation>身份局选项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1766"/>
        <source>The renegade count depends on the player count: 6 may have two, 8 / 10 may also have none</source>
        <translation>内奸数量随人数变化：6 人可选双内奸，8 / 10 人还可选无内奸</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1774"/>
        <source>Renegade win needs at most this many loyalists alive:</source>
        <translation>内奸胜利需要存活：忠臣 ≤</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1775"/>
        <source>When the renegade wins, the loyalists still alive must not exceed this</source>
        <translation>内奸获胜时，场上存活的忠臣数不大于这个值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1776"/>
        <source>Renegade count</source>
        <translation>内奸数量</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1782"/>
        <source>Rebels &lt;=</source>
        <translation>反贼 ≤</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1783"/>
        <source>When the renegade wins, the rebels still alive must not exceed this</source>
        <translation>内奸获胜时，场上存活的反贼数不大于这个值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1789"/>
        <source>Hegemony options</source>
        <translation>国战模式选项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1791"/>
        <source>No rewards</source>
        <translation>不使用奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1792"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1795"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1798"/>
        <source>Rewards immediately</source>
        <translation>立刻结算奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1793"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1796"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1799"/>
        <source>Rewards delayed</source>
        <translation>延迟结算奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1801"/>
        <source>Normal</source>
        <translation>通常</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1802"/>
        <source>Always draw 3</source>
        <translation>始终摸3张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1807"/>
        <source>First-reveal reward</source>
        <translation>首亮奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1809"/>
        <source>Perfect pair</source>
        <translation>珠联璧合</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1811"/>
        <source>Half-HP reward</source>
        <translation>半血奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1813"/>
        <source>Usurper kill</source>
        <translation>野心家击杀</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1835"/>
        <source>Apply</source>
        <translation>应用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1922"/>
        <source>Create new scene (all random)</source>
        <translation>新建方案（全随机）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1954"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2264"/>
        <source>Bot</source>
        <translation>机器人</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1955"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2263"/>
        <source>Player</source>
        <translation>玩家</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1961"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2291"/>
        <source>Random</source>
        <translation>随机</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1962"/>
        <source>Chosen...</source>
        <translation>自选...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1975"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1990"/>
        <source>Draw</source>
        <translation>摸牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1994"/>
        <source>No recover</source>
        <translation>不恢复</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2003"/>
        <source>Initial hand: opening draw (total hand) + specified cards, the rest random; 4 by default</source>
        <translation>初始手牌：开局摸牌数（起手手牌总数）+ 指定牌，余量随机；未设置时沿用默认 4 张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2008"/>
        <source>X (extra general cards): only Shenfengshou Nue, at most 3</source>
        <translation>X（额外武将牌）：仅神封兽鵺可用，最多 3 张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2098"/>
        <source>Delete general</source>
        <translation>删除武将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2099"/>
        <source>Delete "%1" from the candidate list?</source>
        <translation>从候选列表里删除「%1」？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2100"/>
        <source>Delete</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2130"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2132"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2146"/>
        <source>%1 cards</source>
        <translation>%1 张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2131"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2132"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2134"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2146"/>
        <source>None</source>
        <translation>无</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2131"/>
        <source>%1 items</source>
        <translation>%1 件</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2134"/>
        <source>%1 entries</source>
        <translation>%1 项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2135"/>
        <source>%1 marks, %2 mark card types</source>
        <translation>标记 %1 项，标记牌 %2 种</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2235"/>
        <source>One renegade</source>
        <translation>单内奸</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2237"/>
        <source>Two renegades</source>
        <translation>双内奸</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2239"/>
        <source>No renegade</source>
        <translation>无内奸</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2266"/>
        <source>Seat %1 %2</source>
        <translation>%1号 %2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2268"/>
        <source> / %1</source>
        <translation>·%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2274"/>
        <source>Hegemony %1 players</source>
        <translation>国战 %1 人</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2280"/>
        <source>Role mode %1 players</source>
        <translation>身份局 %1 人</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2283"/>
        <source> (two renegades)</source>
        <translation>（双内奸）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2285"/>
        <source> (no renegade)</source>
        <translation>（无内奸）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2288"/>
        <source>Current scene: %1, %2, seed %3
%4</source>
        <translation>当前方案：%1，%2，种子 %3
%4</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2290"/>
        <source>Seats locked</source>
        <translation>座位锁定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2290"/>
        <source>Seats random</source>
        <translation>座位随机</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2495"/>
        <source>Seat %1 - equip area</source>
        <translation>第 %1 座 · 装备区</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2496"/>
        <source>Seat %1 - judge area</source>
        <translation>第 %1 座 · 判定区</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2533"/>
        <source>Seat %1 - X (extra general cards)</source>
        <translation>第 %1 座 · X（额外武将牌）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2637"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2643"/>
        <source>Cannot save</source>
        <translation>无法保存</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2637"/>
        <source>Cannot create directory: %1</source>
        <translation>无法创建目录：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2643"/>
        <source>Cannot write: %1</source>
        <translation>无法写入：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2653"/>
        <source>Save scene</source>
        <translation>保存方案</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2671"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2716"/>
        <source>Config unavailable</source>
        <translation>配置不可用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2674"/>
        <source>Saved and loaded: %1</source>
        <translation>已保存并载入：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2679"/>
        <source>Import scene</source>
        <translation>导入方案</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2691"/>
        <source>Import failed</source>
        <translation>导入失败</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2691"/>
        <source>Cannot copy to: %1</source>
        <translation>无法复制到：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2700"/>
        <source>Imported: %1</source>
        <translation>已导入：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2706"/>
        <source>Cannot apply</source>
        <translation>无法应用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2706"/>
        <source>At least one seat must remain.</source>
        <translation>至少要保留一个座位。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2727"/>
        <source>New scene (all random)</source>
        <translation>新方案（全随机）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2729"/>
        <source>Role mode, 5 players (all random)</source>
        <translation>身份局 5 人（全随机）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2730"/>
        <source>Role mode, 6 players (all random)</source>
        <translation>身份局 6 人（全随机）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2731"/>
        <source>Role mode, 8 players (all random)</source>
        <translation>身份局 8 人（全随机）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2745"/>
        <source>%1 (%2 seats)</source>
        <translation>%1（%2 座）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2776"/>
        <source>Cannot read: %1</source>
        <translation>无法读取：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2785"/>
        <source>Parse failed: %1</source>
        <translation>解析失败：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2871"/>
        <source>Loaded: %1</source>
        <translation>已载入：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1690"/>
        <source>Chained</source>
        <translation>横置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2005"/>
        <source>Chained when the game starts</source>
        <translation>游戏开始时横置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1674"/>
        <source>Delete preset</source>
        <translation>删档</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1675"/>
        <source>Delete the selected preset file; the built-in entries cannot be deleted</source>
        <translation>删除当前选中的预设文件；内置方案不可删除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2734"/>
        <source>Delete "%1"? This cannot be undone.</source>
        <translation>确定删除「%1」？此操作无法撤销。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2742"/>
        <source>Cannot delete</source>
        <translation>无法删除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2742"/>
        <source>Cannot delete: %1</source>
        <translation>无法删除：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2748"/>
        <source>Deleted: %1</source>
        <translation>已删除：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2922"/>
        <source>Unsaved changes</source>
        <translation>方案已修改</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2923"/>
        <source>The scene has been changed. Save it as a preset?</source>
        <translation>方案数据已被调整，是否另存为预设保存？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2926"/>
        <source>Apply without saving</source>
        <translation>不保存直接应用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2046"/>
        <source>Deck top</source>
        <translation>牌堆顶</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2047"/>
        <source>Set the top cards of the draw pile in draw order</source>
        <translation>按摸牌顺序设置牌堆顶的牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2808"/>
        <source>Deck top (%1)</source>
        <translation>牌堆顶 (%1)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1928"/>
        <source>Role</source>
        <translation>身份</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2236"/>
        <source>Seat role: Auto deals roles in seat order; a named role takes this seat and the rest are filled in order</source>
        <translation>座位身份：自动 = 按座位顺序发身份；指定后该座位拿对应身份，其余座位从剩下的身份里按顺序补</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="2570"/>
        <source>Auto</source>
        <translation>自动</translation>
    </message>
</context>
<context>
    <name>AITestHandDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="626"/>
        <source>Initial hand</source>
        <translation>初始手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="637"/>
        <source>Show all</source>
        <translation>全部明置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="638"/>
        <source>Tick "shown" for every specified card in the table</source>
        <translation>把表格里所有指定牌的「明置」一起勾上</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="648"/>
        <source>Card name</source>
        <translation>牌名</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="648"/>
        <source>Suit and rank</source>
        <translation>花色点数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="648"/>
        <source>Count</source>
        <translation>张数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="648"/>
        <source>Shown</source>
        <translation>明置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="665"/>
        <source>Add cards...</source>
        <translation>添加牌...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="666"/>
        <source>Remove selected</source>
        <translation>删除选中</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="675"/>
        <source>Initial hand size</source>
        <translation>初始手牌数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="676"/>
        <source>Cards each player draws at the start, i.e. the total opening hand (4 by default)</source>
        <translation>开局每人摸的牌数，也就是起手手牌总数（默认 4 张）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="690"/>
        <source>Added hand cards are face down by default (only that seat sees them); ticking "Shown" makes them visible to everyone without changing the count.</source>
        <translation>新增的手牌默认暗置（只有该座位自己看得到）；勾选「明置」后这些牌对所有人可见，手牌数不变。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="718"/>
        <source>Wrong count</source>
        <translation>张数不对</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="719"/>
        <source>%1 specified cards exceed the total hand size of %2.</source>
        <translation>指定牌共 %1 张，超过手牌总数 %2 张。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="776"/>
        <source>Any</source>
        <translation>任意</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="790"/>
        <source>When ticked, this card is shown from the start: visible to all, still counted in hand</source>
        <translation>勾选后这张牌开局即明置：所有玩家可见，但仍计入手牌数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="827"/>
        <source>Select hand cards</source>
        <translation>选择手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="889"/>
        <source>%1 specified cards exceed the total of %2</source>
        <translation>指定牌 %1 张，已超过总数 %2 张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="891"/>
        <source>%1 specified cards, the other %2 random</source>
        <translation>指定牌 %1 张，其余 %2 张随机</translation>
    </message>
</context>
<context>
    <name>AITestMarkDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1293"/>
        <source>Marks and mark cards</source>
        <translation>标记与标记牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1297"/>
        <source>Marks (numeric)</source>
        <translation>标记（数值）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1299"/>
        <source>Marks</source>
        <translation>标记</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1299"/>
        <source>Value</source>
        <translation>数值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1301"/>
        <source>Add marks...</source>
        <translation>添加标记...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1302"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1332"/>
        <source>Remove selected</source>
        <translation>删除选中</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1313"/>
        <source>Mark cards (cards on the general card)</source>
        <translation>标记牌（武将牌上的牌）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1315"/>
        <source>Pile name</source>
        <translation>牌堆名</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1315"/>
        <source>Cards</source>
        <translation>牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1315"/>
        <source>Count</source>
        <translation>张数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1327"/>
        <source>Without specified cards the pile is taken at random; double-click a row to name the exact cards.</source>
        <translation>不指定牌时从牌堆随机取；双击一行可以指定具体是哪几张牌。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1330"/>
        <source>Add pile...</source>
        <translation>添加牌堆...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1331"/>
        <source>Pick cards...</source>
        <translation>指定牌...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1488"/>
        <source>Random</source>
        <translation>随机</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1503"/>
        <source>, </source>
        <translation>、</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1517"/>
        <source>No mark to add</source>
        <translation>没有可加的标记</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1517"/>
        <source>Every mark used by existing skills is already listed.</source>
        <translation>现有技能用过的标记都已在列表里了。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1521"/>
        <source>Select marks</source>
        <translation>选择标记</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1535"/>
        <source>No mark card to add</source>
        <translation>没有可加的标记牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1535"/>
        <source>Every mark card used by existing skills is already listed.</source>
        <translation>现有技能用过的标记牌都已在列表里了。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1539"/>
        <source>Select piles</source>
        <translation>选择牌堆</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1554"/>
        <source>Select a row first</source>
        <translation>先选一行</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1554"/>
        <source>Select a pile in the list first.</source>
        <translation>请先在列表里选中一个牌堆。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="1582"/>
        <source>Select mark cards</source>
        <translation>选择标记牌</translation>
    </message>
</context>
<context>
    <name>AITestPickDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="330"/>
        <source>Filter by keyword...</source>
        <translation>输入关键字筛选…</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="334"/>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="430"/>
        <source>At most %1 can be added, %2 selected</source>
        <translation>最多只能添加 %1 张，已选 %2 张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="354"/>
        <source>Add -&gt;</source>
        <translation>添加 →</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="355"/>
        <source>&lt;- Remove</source>
        <translation>← 移除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="356"/>
        <source>Clear</source>
        <translation>清空</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="415"/>
        <source>Limit reached</source>
        <translation>已达上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/aitestdialog.cpp" line="416"/>
        <source>At most %1 extra general cards can be added; remove some first.</source>
        <translation>最多只能添加 %1 张额外武将牌，请先移除已有的。</translation>
    </message>
</context>
<context>
    <name>AboutUsDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/AboutUs.cpp" line="13"/>
        <source>About Us</source>
        <translation>关于我们</translation>
    </message>
</context>
<context>
    <name>BanlistDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="380"/>
        <source>Select generals that are excluded</source>
        <translation>选择排除的人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="412"/>
        <source>Add ...</source>
        <translation>添加 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="413"/>
        <source>Remove</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="413"/>
        <source>Clear</source>
        <translation>清空</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="414"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
</context>
<context>
    <name>BroadcastBox</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="873"/>
        <source>Broadcast</source>
        <translation>广播</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="876"/>
        <source>Please input the message to broadcast</source>
        <translation>请输入要广播的信息</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="883"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
</context>
<context>
    <name>Card</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/card.cpp" line="323"/>
        <source>NoSuitRed</source>
        <translation>红色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/card.cpp" line="327"/>
        <source>NoSuitBlack</source>
        <translation>黑色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/card.cpp" line="331"/>
        <source>NoSuit</source>
        <translation>无色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/card.cpp" line="371"/>
        <source>&lt;font color=%1&gt;&lt;b&gt;[%2]&lt;/b&gt; %3&lt;/font&gt;</source>
        <translation>&lt;font color=%1&gt;&lt;b&gt;【%2】&lt;/b&gt; %3&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/card.cpp" line="785"/>
        <source>Subcard must not be virtual card!</source>
        <translation>子卡不能是虚拟卡牌 !</translation>
    </message>
</context>
<context>
    <name>CardOverview</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="14"/>
        <source>Card Overvew</source>
        <translation>卡牌一览</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="39"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="44"/>
        <source>Suit</source>
        <translation>花色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="49"/>
        <source>Point</source>
        <translation>点数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="54"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="59"/>
        <source>Subtype</source>
        <translation>子类型</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="64"/>
        <source>Package</source>
        <translation>包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="121"/>
        <source>Play (male)</source>
        <translation>男性配音</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="140"/>
        <source>Play (female)</source>
        <translation>女性配音</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="149"/>
        <source>Play audio effect</source>
        <translation>音效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="162"/>
        <source>Get this card</source>
        <translation>获得卡牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="117"/>
        <source>&lt;font color=#FFFF33&gt;This is an Lua extension&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;该包为Lua扩展包&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="157"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="157"/>
        <source>These packages don't contain this card</source>
        <translation>此牌所在卡牌包已禁用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="24"/>
        <source>Mode</source>
        <translation>模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="28"/>
        <source>Identity mode</source>
        <translation>身份模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="29"/>
        <source>Hegemony mode</source>
        <translation>国战模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="44"/>
        <source>Reform mode</source>
        <translation>改革模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="204"/>
        <source>This card belongs to the other mode and cannot be used here</source>
        <translation>该卡牌属于另一模式，无法在当前模式使用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="43"/>
        <source>Filter</source>
        <translation>筛选</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.ui" line="50"/>
        <source>Search</source>
        <translation>搜索</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="169"/>
        <source>Basic card</source>
        <translation>基本牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="170"/>
        <source>Trick card</source>
        <translation>锦囊牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="171"/>
        <source>Equip card</source>
        <translation>装备牌</translation>
    </message>
</context>
<context>
    <name>CardSearch</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="62"/>
        <source>Search card</source>
        <translation>搜索卡牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="69"/>
        <source>Card name, suit, type, point or package</source>
        <translation>牌名、花色、类型、点数或卡包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="72"/>
        <source>&lt;font color=#000000&gt;Part of a card name, suit, type, point or package is enough. '?' and '*' are available as wildcards.&lt;/font&gt;</source>
        <translation>&lt;font color=#000000&gt;输入牌名、花色、类型、点数或卡包的一部分即可，可使用'?'与'*'通配符&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="82"/>
        <source>Clear</source>
        <translation>清除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="84"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="129"/>
        <source>Search results: %1</source>
        <translation>共 %1 张牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="120"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="120"/>
        <source>Suit</source>
        <translation>花色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="120"/>
        <source>Color</source>
        <translation>颜色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="120"/>
        <source>Point</source>
        <translation>点数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="120"/>
        <source>Package</source>
        <translation>包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="120"/>
        <source>Any</source>
        <translation>全部</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="120"/>
        <source>Black</source>
        <translation>黑色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/cardoverview.cpp" line="120"/>
        <source>Red</source>
        <translation>红色</translation>
    </message>
</context>
<context>
    <name>ChooseGeneralBox</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosegeneralbox.cpp" line="151"/>
        <source>fight</source>
        <translation>出战</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosegeneralbox.cpp" line="230"/>
        <source>head_general</source>
        <translation>主将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosegeneralbox.cpp" line="234"/>
        <source>deputy_general</source>
        <translation>副将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosegeneralbox.cpp" line="307"/>
        <source>Please select one general</source>
        <translation>请选择一位人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosegeneralbox.cpp" line="307"/>
        <source>Please select the same nationality generals</source>
        <translation>请选择一对同国籍人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosegeneralbox.cpp" line="307"/>
        <source>Please select two generals</source>
        <translation>请选择两名武将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosegeneralbox.cpp" line="307"/>
        <source>Please select one more general</source>
        <translation>请再选择一名武将</translation>
    </message>
</context>
<context>
    <name>ChooseGeneralDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="51"/>
        <source>Choose general</source>
        <translation>选择人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="173"/>
        <source>Your seat is %1. role is %2</source>
        <translation>你是 %1号位，你的阵营是 %2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="177"/>
        <source>Your role is %1</source>
        <translation>你的身份是 %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="179"/>
        <source>The lord has chosen %1. Your seat is %2. %3</source>
        <translation>主公选择了 %1，你处于 %2号位，%3</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="203"/>
        <source>Free choose ...</source>
        <translation>自由选将 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="236"/>
        <source>Teammate's candidates (click to recommend)</source>
        <translation>队友候选（点击即推荐）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="240"/>
        <source>You can recommend a general to %1, but the choice is still his.</source>
        <translation>你可以向 %1 推荐人物，但选择权仍在他。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="252"/>
        <source>Your teammate has already chosen this general</source>
        <translation>队友已经选了这个人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="259"/>
        <source>Your teammate has chosen %1.</source>
        <translation>队友选择了 %1。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="269"/>
        <source>Recommended by your teammate</source>
        <translation>队友推荐</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="272"/>
        <source>Your teammate recommends %1.</source>
        <translation>队友推荐你选 %1。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="386"/>
        <source>Recommended</source>
        <translation>推荐</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="420"/>
        <source>Picked by teammate</source>
        <translation>队友已选</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="470"/>
        <source>You recommended this general</source>
        <translation>您已推荐</translation>
    </message>
</context>
<context>
    <name>ChooseTriggerOrderBox</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosetriggerorderbox.cpp" line="267"/>
        <source>cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosetriggerorderbox.cpp" line="310"/>
        <source>Please Select Trigger Order</source>
        <translation>请选择技能发动顺序</translation>
    </message>
</context>
<context>
    <name>Client</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="415"/>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2006"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="415"/>
        <source>Setup string can not be parsed: %1</source>
        <translation>设置字符串没能成功解析: %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="810"/>
        <source>&lt;p align = "center"&gt;Game will start in &lt;b&gt;%1&lt;/b&gt; seconds...&lt;/p&gt;</source>
        <translation>&lt;p align = "center"&gt;游戏将在 &lt;b&gt;%1&lt;/b&gt; 秒后开始...&lt;/p&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="866"/>
        <source>Your role is %1</source>
        <translation>你的身份是 %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="868"/>
        <source>
 wait for the lord player choosing general, please</source>
        <translation>
请等待主公选择人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1133"/>
        <source>The argument (%1) of command %2 does not conform the format %3</source>
        <translation>命令 %2 的参数 (%1) 不符合其格式 %3</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1134"/>
        <source>Command format warning</source>
        <translation>命令格式警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1173"/>
        <source>&lt;br/&gt; &lt;b&gt;Notice&lt;/b&gt;: %1&lt;br/&gt;</source>
        <translation>&lt;br/&gt; &lt;b&gt;操作提示&lt;/b&gt;: %1&lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1213"/>
        <source>Do you want to invoke skill [%1] ?</source>
        <translation>你想发动技能“%1”吗?</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1217"/>
        <source>Do you want to invoke skill [%1] to %2 ?</source>
        <translation>你想对%2发动技能“%1”吗?</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1243"/>
        <source>%1 initiated a vote for disadvataged side to claim capitulation. Click "OK" to surrender or "Cancel" to resist.</source>
        <translation>%1 要求所有人表决是否投降。 点【确定】表示你要投降，点【取消】拒绝向其他玩家投降。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1246"/>
        <source>&lt;br/&gt; &lt;b&gt;Notice&lt;/b&gt;: if all people on your side decides to surrender. You'll lose this game.</source>
        <translation>&lt;br/&gt;&lt;b&gt;注意&lt;/b&gt;：如果所有同阵营的玩家决定投降，你将输掉这局游戏。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1257"/>
        <source>Do you want to use the luck card?</source>
        <translation>你想使用手气卡吗？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1294"/>
        <source>Do you want to use nullification to trick card %1 from %2?</source>
        <translation>是否对 %2 的 %1 使用【无懈可击】？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1296"/>
        <source>%1 used trick card %2 to %3 &lt;br&gt;Do you want to use nullification?</source>
        <translation>%1 对 %3 使用锦囊【%2】 &lt;br&gt;是否使用【无懈可击】？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1808"/>
        <source>Draw pile: &lt;b&gt;%1&lt;/b&gt;, discard pile: &lt;b&gt;%2&lt;/b&gt;, swap times: &lt;b&gt;%3&lt;/b&gt;</source>
        <translation>摸牌堆:&lt;b&gt;%1&lt;/b&gt;,弃牌堆:&lt;b&gt;%2&lt;/b&gt;,洗牌次数:&lt;b&gt;%3&lt;/b&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1827"/>
        <source>Please discard %1 card(s), include equip</source>
        <translation>请弃置 %1 张牌，包括装备区的牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1829"/>
        <source>Please discard %1 card(s), only hand cards is allowed</source>
        <translation>请弃置 %1 张手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1832"/>
        <source>%1 %2 cards(s) are required at least</source>
        <translation>你需要至少弃置 %1 张%2牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1832"/>
        <source>hand</source>
        <translation>手</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1865"/>
        <source>Please give %1 cards to exchange</source>
        <translation>请选择用于交换的 %1 张手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1867"/>
        <source>Please give at most %1 cards to exchange.&lt;br /&gt;You can give %2 cards at least</source>
        <translation>请选择至多 %1 张牌用于交换。&lt;br /&gt;你至少可以交换 %2 张牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1993"/>
        <source>Game is over now</source>
        <translation>游戏已经结束</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1995"/>
        <source>Invalid signup string</source>
        <translation>无效的登录字符串</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1997"/>
        <source>Invalid operation</source>
        <translation>无效的操作</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="1999"/>
        <source>Operation not implemented</source>
        <translation>操作暂未实现</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2001"/>
        <source>Username is incorrect</source>
        <translation>用户名错误</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2003"/>
        <source>Unknown warning: %1</source>
        <translation>未知警告: %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2261"/>
        <source>You are dying, please provide %1 peach(es)(or analeptic) to save yourself</source>
        <translation>你处于濒死状态，请提供 %1 个【桃】（或【酒】）来自救</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2266"/>
        <source>%1 is dying, please provide %2 peach(es) to save him</source>
        <translation>%1 处于濒死状态，请提供 %2 个【桃】来挽救该角色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2302"/>
        <source>%1 request you to show one hand card</source>
        <translation>%1 要求你展示一张手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2452"/>
        <source>Please play a card for pindian</source>
        <translation>请出一张卡牌用于拼点</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2455"/>
        <source>%1 ask for you to play a card to pindian</source>
        <translation>%1 要求你出一张卡牌用于拼点</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2481"/>
        <source>Please distribute %1 cards %2 as you wish</source>
        <translation>请将 %1 张牌交给任意一名%2角色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2481"/>
        <source>to another player</source>
        <translation>给其他角色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2522"/>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2526"/>
        <source>&lt;br/&gt; &lt;b&gt;Source&lt;/b&gt;: %1&lt;br/&gt;</source>
        <translation>&lt;br/&gt; &lt;b&gt;技能来源&lt;/b&gt;: %1&lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2524"/>
        <source>Please choose a player</source>
        <translation>请选择一名玩家</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2589"/>
        <source>&lt;font color='red'&gt;System: %1&lt;/font&gt;</source>
        <translation>&lt;font color='red'&gt;系统: %1&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/client.cpp" line="2607"/>
        <source>&lt;font color='%1'&gt;[%2] said: %3 &lt;/font&gt;</source>
        <translation>&lt;font color='%1'&gt;[%2] 说: %3 &lt;/font&gt;</translation>
    </message>
</context>
<context>
    <name>ClientLogBox</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="22"/>
        <source>&lt;font color='%1'&gt;------------------------------&lt;/font&gt;</source>
        <translation>&lt;font color='%1'&gt;───────────────&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="93"/>
        <source>using</source>
        <translation>使用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="95"/>
        <source>playing</source>
        <translation>打出</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="97"/>
        <source>recasting</source>
        <translation>重铸</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="103"/>
        <source>carry out</source>
        <translation>执行了</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="103"/>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="135"/>
        <source>use skill</source>
        <translation>发动了</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="104"/>
        <source>effect</source>
        <translation>的效果</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="117"/>
        <source>%from %2 [%1] %3</source>
        <translation>%from %2“%1”%3</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="119"/>
        <source>%from %3 [%1] %4, and the cost is %2</source>
        <translation>%from %3“%1”%4弃置了 %2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="122"/>
        <source>%from %4 [%1] %5, %3 [%2]</source>
        <translation>%from %4“%1”%5，%3了 %2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="124"/>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="135"/>
        <source>%from %5 [%1] %6 %4 %2 as %3</source>
        <translation>%from %5“%1”%6将 %2 当成 %3 %4</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="137"/>
        <source>Due to the effect of [%1], %from %4 %2 as %3</source>
        <translation>由于“%1”的效果，%from 的 %2 被视为 %3 %4</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="139"/>
        <source>%from %2 %1</source>
        <translation>%from %2了 %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="142"/>
        <source>, target is %to</source>
        <translation>，目标是 %to</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/clientlogbox.cpp" line="172"/>
        <source>Log string is not well formatted: %1</source>
        <translation>游戏日志没有格式化好: %1</translation>
    </message>
</context>
<context>
    <name>ConfigDialog</name>
    <message>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <source>Scan the saved replays and count win rates by mode, camp and general</source>
        <translation>扫描已保存的录像，按模式、阵营和武将统计胜率</translation>
    </message>
    <message>
        <source>Count Win Rate from Replays</source>
        <translation>从录像统计胜率</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="23"/>
        <source>Config dialog</source>
        <translation>配置对话框</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="33"/>
        <source>Environment</source>
        <translation>环境</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="41"/>
        <source>Background</source>
        <translation>背景</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="51"/>
        <source>Setup background</source>
        <translation>设置背景图片</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="85"/>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="141"/>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="227"/>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="614"/>
        <source>Browse ...</source>
        <translation>浏览 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="92"/>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="148"/>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="234"/>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="624"/>
        <source>Reset</source>
        <translation>重置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="107"/>
        <source>Setup tableBg</source>
        <translation>设置游戏时背景</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="161"/>
        <source>No indicator</source>
        <translation>不显示指示线</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="168"/>
        <source>No equip anim</source>
        <translation>禁用装备特效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="175"/>
        <source>Use Lord Backdrop</source>
        <translation>背景变化（主公）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="187"/>
        <source>Audio</source>
        <translation>音频</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="195"/>
        <source>Setup background music</source>
        <translation>设置背景音乐</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="247"/>
        <source>Enable last word</source>
        <translation>启用阵亡音效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="254"/>
        <source>Enable background music</source>
        <translation>启用背景音乐</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="264"/>
        <source>Enable effects</source>
        <translation>启用人物技能及卡牌声效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="274"/>
        <source>Enable lord background music</source>
        <translation>背景音乐（主公）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="288"/>
        <source>BGM    Volume</source>
        <translation>背景音乐音量</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="315"/>
        <source>Effect Volume</source>
        <translation>声音效果音量</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="343"/>
        <source>Font setup</source>
        <translation>字体设置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="351"/>
        <source>Application font</source>
        <translation>应用程序字体</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="371"/>
        <source>Set application font</source>
        <translation>设置应用程序字体</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="382"/>
        <source>Text edit font</source>
        <translation>文本框字体</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="402"/>
        <source>Font ...</source>
        <translation>字体 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="409"/>
        <source>Color ...</source>
        <translation>颜色 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="437"/>
        <source>Game</source>
        <translation>游戏</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="447"/>
        <source>Never nullify my single target trick</source>
        <translation>从不对自己使用的单目标锦囊使用【无懈可击】</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="460"/>
        <source>Enable auto target</source>
        <translation>自动选择唯一目标</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="473"/>
        <source>Enable intellectual selection</source>
        <translation>智能选牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="486"/>
        <source>Enable double-click</source>
        <translation>双击牌或头像使用牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="496"/>
        <source>use default hero skin</source>
        <translation>使用默认皮肤游戏</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="506"/>
        <source>Enable Auto Update</source>
        <translation>启用自动更新</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="513"/>
        <source>Enable auto trust after repeated timeouts</source>
        <translation>连续超时后自动托管</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="518"/>
        <source>A single-player game trusts after the second finished countdown in a row; a nullification question in an online room needs four.</source>
        <translation>单机对局连续两次读条结束即托管；联机的无懈可击询问需连续四次读条结束。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="525"/>
        <source>Timeouts before auto trust (ordinary prompts)</source>
        <translation>自动托管前的连续超时次数（普通询问）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="126"/>
        <source xml:space="preserve"> times</source>
        <translation xml:space="preserve"> 次</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="538"/>
        <source>Bubble chat box delay(seconds)</source>
        <translation>气泡聊天框显示时间</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="539"/>
        <source>Game Record</source>
        <translation>游戏录像</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="547"/>
        <source>Enable Auto Save</source>
        <translation>启用自动保存</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="563"/>
        <source>Network Game Only</source>
        <translation>只保存联机游戏</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.ui" line="580"/>
        <source>Setup Record Paths</source>
        <translation>设置录像保存路径</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="51"/>
        <source> second</source>
        <translation>秒</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="100"/>
        <source>Select a background image</source>
        <translation>请选择一张背景图片</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="100"/>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="130"/>
        <source>Images (*.png *.bmp *.jpg)</source>
        <translation>图片 (*.png *.bmp *.jpg)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="130"/>
        <source>Select a tableBg image</source>
        <translation>请选择一张游戏时背景图片</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="155"/>
        <source>Select a Record Paths</source>
        <translation>选择一个回放路径</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="240"/>
        <source>Select a background music</source>
        <translation>请选择背景音乐文件</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/configdialog.cpp" line="240"/>
        <source>Audio files (*.wav *.mp3 *.ogg)</source>
        <translation>音频文件 (*.wav *.mp3 *.ogg)</translation>
    </message>
    <message>
        <source>Shortcut</source>
        <translation>快捷键</translation>
    </message>
    <message>
        <source>Hotkey</source>
        <translation>热键</translation>
    </message>
    <message>
        <source>Phrase</source>
        <translation>短语</translation>
    </message>
    <message>
        <source>Enable in-game hotkeys</source>
        <translation>启用游戏快捷键</translation>
    </message>
    <message>
        <source>Click a key field and press the new combination.</source>
        <translation>点击键位后按下新的组合键。</translation>
    </message>
    <message>
        <source>Action</source>
        <translation>功能</translation>
    </message>
    <message>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <source>Restore default shortcuts</source>
        <translation>恢复默认键位</translation>
    </message>
    <message>
        <source>These entries are shown on the quick-chat panel of the chat box. Double-click an entry, or select it and click Edit, to change it.</source>
        <translation>这些短语显示在聊天框的快捷发送面板中，双击条目或选中后点击「修改」即可编辑。</translation>
    </message>
    <message>
        <source>Edit</source>
        <translation>修改</translation>
    </message>
    <message>
        <source>When there are more than 10 entries the panel keeps its height and the rest can be scrolled.</source>
        <translation>超过 10 条时面板高度不变，其余条目通过滚动查看。</translation>
    </message>
    <message>
        <source>Add</source>
        <translation>添加</translation>
    </message>
    <message>
        <source>Remove</source>
        <translation>删除</translation>
    </message>
    <message>
        <source>Move up</source>
        <translation>上移</translation>
    </message>
    <message>
        <source>Move down</source>
        <translation>下移</translation>
    </message>
    <message>
        <source>Restore defaults</source>
        <translation>恢复默认</translation>
    </message>
    <message>
        <source>Conflicting shortcuts</source>
        <translation>快捷键冲突</translation>
    </message>
    <message>
        <source>%1 and %2 are both assigned to %3.</source>
        <translation>%1 与 %2 都绑定到了 %3。</translation>
    </message>
</context>
<context>
    <name>ConnectionDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="99"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="117"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="125"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="128"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="134"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="144"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="150"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="303"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="99"/>
        <source>The user name can not be empty!</source>
        <translation>用户名不能为空!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="117"/>
        <source>This pattern is not supported, please recheck your input.</source>
        <translation>当前地址形式不受支持，请检查输入。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="125"/>
        <source>This operation is not implemented yet. Sorry for my laziness.</source>
        <translation>当前操作还没有实现。我咕咕咕了。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="128"/>
        <source>This operation is not supported, please recheck your input.</source>
        <translation>当前操作不受支持，请检查输入。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="134"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="144"/>
        <source>The connection name is incorrect, please recheck your input.</source>
        <translation>连接名错误，请检查输入。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="150"/>
        <source>Please input valid host address!&lt;br /&gt;Starts with 0.9.7 the address must begin with "qths://".</source>
        <translation>请输入有效的主机地址！&lt;br /&gt;从0.9.7版本开始，地址需要以“qths://”开头。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="154"/>
        <source>Sanguosha-fans</source>
        <translation>三国杀fans</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="155"/>
        <source>Notice</source>
        <translation>提示</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="156"/>
        <source>You are meant to join the game using the default nickname.&lt;br /&gt;We suggest that you change the nickname to identify the unique you for convenience.&lt;br /&gt;&lt;br /&gt;Do you want to change the nickname now?</source>
        <translation>您将要使用默认昵称进入游戏。&lt;br /&gt;我们建议您修改一下昵称，以方便在游戏中鉴别自己。&lt;br /&gt;&lt;br /&gt;现在修改昵称吗？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="176"/>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="178"/>
        <source>Connection setup</source>
        <translation>连接设置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="184"/>
        <source>Name:</source>
        <translation>名称:</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="185"/>
        <source>Host:</source>
        <translation>主机:</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="187"/>
        <source>Avatar:</source>
        <translation>头像:</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="198"/>
        <source>Fill Reconnection Information</source>
        <translation>填写断线重连信息</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="200"/>
        <source>Detect LAN ...</source>
        <translation>探测局域网 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="202"/>
        <source>Clear history</source>
        <translation>清除历史记录</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="204"/>
        <source>Change avatar</source>
        <translation>修改头像</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="223"/>
        <source>Connect</source>
        <translation>连接</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="227"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="303"/>
        <source>Please fill the server information before we fill reconnection information for you.</source>
        <translation>请在填写断线重连信息之前手工填写服务器信息。</translation>
    </message>
</context>
<context>
    <name>DamageMakerDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3647"/>
        <source>Damage maker</source>
        <translation>伤害制造器</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3656"/>
        <source>Normal</source>
        <translation>普通</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3657"/>
        <source>Thunder</source>
        <translation>雷电</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3658"/>
        <source>Fire</source>
        <translation>火焰</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3659"/>
        <source>Recover HP</source>
        <translation>体力回复</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3660"/>
        <source>Lose HP</source>
        <translation>流失体力</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3661"/>
        <source>Lose Max HP</source>
        <translation>流失体力上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3662"/>
        <source>Reset Max HP</source>
        <translation>重置体力上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3668"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3676"/>
        <source>Damage source</source>
        <translation>伤害来源</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3677"/>
        <source>Damage target</source>
        <translation>伤害目标</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3678"/>
        <source>Damage nature</source>
        <translation>伤害属性</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3679"/>
        <source>Damage point</source>
        <translation>伤害点数</translation>
    </message>
</context>
<context>
    <name>Dashboard</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="189"/>
        <source>Trusting ...</source>
        <translation>托管中 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1146"/>
        <source>Sort handcards</source>
        <translation>整理手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1148"/>
        <source>Sort by type</source>
        <translation>按类型排序</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1151"/>
        <source>Sort by suit</source>
        <translation>按花色排序</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1154"/>
        <source>Sort by number</source>
        <translation>按点数排序</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1224"/>
        <source>Hand cards visible to viewers</source>
        <translation>手牌对观战者可见</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1229"/>
        <source>Role visible to viewers</source>
        <translation>身份对观战者可见</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1234"/>
        <source>Allow being spectated</source>
        <translation>允许被观战</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1239"/>
        <source>Allow viewers to speak</source>
        <translation>允许观战者发言</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="1245"/>
        <source>Stop spectating</source>
        <translation>退出观战</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/dashboard.cpp" line="722"/>
        <source>After you die, press [ or ] to spectate and switch targets, or double-click another player to watch him.</source>
        <translation>死亡后按 [ 或 ] 键观战并切换目标，也可以双击其他玩家头像来观战。</translation>
    </message>
</context>
<context>
    <name>DeathNoteDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3615"/>
        <source>Death note</source>
        <translation>死亡笔记</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3623"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3627"/>
        <source>Killer</source>
        <translation>凶手</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3628"/>
        <source>Victim</source>
        <translation>遇害者</translation>
    </message>
</context>
<context>
    <name>DistanceViewDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="63"/>
        <source>Distance view</source>
        <translation>查看距离</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="75"/>
        <source>From</source>
        <translation>从</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="76"/>
        <source>To</source>
        <translation>至</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="77"/>
        <source>Left</source>
        <translation>左距离</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="78"/>
        <source>Right</source>
        <translation>右距离</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="79"/>
        <source>Minimum</source>
        <translation>较小值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="82"/>
        <source>Distance correct</source>
        <translation>距离修正</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="90"/>
        <source>In attack range</source>
        <translation>在攻击范围内</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="91"/>
        <source>Final</source>
        <translation>最终结果</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="111"/>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="112"/>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="113"/>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="141"/>
        <source>Not exist</source>
        <translation>不存在</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="138"/>
        <source>Yes</source>
        <translation>是</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/distanceviewdialog.cpp" line="138"/>
        <source>No</source>
        <translation>否</translation>
    </message>
</context>
<context>
    <name>Engine</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="56"/>
        <source>2 players</source>
        <translation>2 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="57"/>
        <source>3 players</source>
        <translation>3 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="58"/>
        <source>4 players</source>
        <translation>4 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="59"/>
        <source>5 players</source>
        <translation>5 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="60"/>
        <source>6 players</source>
        <translation>6 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="61"/>
        <source>6 players (2 renegades)</source>
        <translation>6 人局 [双内奸]</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="62"/>
        <source>7 players</source>
        <translation>7 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="63"/>
        <source>8 players</source>
        <translation>8 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="64"/>
        <source>8 players (2 renegades)</source>
        <translation>8 人局 [双内奸]</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="65"/>
        <source>8 players (0 renegade)</source>
        <translation>8 人局 [无内奸]</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="66"/>
        <source>9 players</source>
        <translation>9 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="67"/>
        <source>10 players</source>
        <translation>10 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="68"/>
        <source>10 players (1 renegade)</source>
        <translation>10 人局 [单内奸]</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="69"/>
        <source>10 players (0 renegade)</source>
        <translation>10 人局 [无内奸]</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="70"/>
        <source>hegemony 2 players</source>
        <translation>国战 2 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="71"/>
        <source>hegemony 3 players</source>
        <translation>国战 3 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="72"/>
        <source>hegemony 4 players</source>
        <translation>国战 4 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="73"/>
        <source>hegemony 5 players</source>
        <translation>国战 5 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="74"/>
        <source>hegemony 6 players</source>
        <translation>国战 6 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="75"/>
        <source>hegemony 7 players</source>
        <translation>国战 7 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="76"/>
        <source>hegemony 8 players</source>
        <translation>国战 8 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="77"/>
        <source>hegemony 9 players</source>
        <translation>国战 9 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="78"/>
        <source>hegemony 10 players</source>
        <translation>国战 10 人局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="80"/>
        <source>Peasants vs Landlord</source>
        <translation>斗地主</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="81"/>
        <source>contest 2v2</source>
        <translation>欢乐2v2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="83"/>
        <source>Custom Scenario</source>
        <translation>自定义剧场</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/engine.cpp" line="113"/>
        <source>Duplicated skill : %1</source>
        <translation>重复技能: %1</translation>
    </message>
</context>
<context>
    <name>FreeChooseDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="243"/>
        <source>Free choose generals</source>
        <translation>自由选择人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="287"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/choosegeneraldialog.cpp" line="290"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
</context>
<context>
    <name>GeneralOverview</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="29"/>
        <source>General Overview</source>
        <translation>人物一览</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="54"/>
        <source>Nick</source>
        <translation>称号</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="59"/>
        <source>General</source>
        <translation>人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="64"/>
        <source>Kingdom</source>
        <translation>势力</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="69"/>
        <source>MaxHP</source>
        <translation>体力上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="74"/>
        <source>Package</source>
        <translation>包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="105"/>
        <source>Illustrator</source>
        <translation>插画</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="125"/>
        <source>Origin</source>
        <translation>来源</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="144"/>
        <source>changeHeroSkin</source>
        <translation>更换人物皮肤</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="162"/>
        <source>changeGeneral</source>
        <translation>替换为主将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="169"/>
        <source>changeGeneral2</source>
        <translation>替换为副将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="178"/>
        <source>Skill</source>
        <translation>技能</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="223"/>
        <source>Designer</source>
        <translation>设计</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="243"/>
        <source>CV</source>
        <translation>配音</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="253"/>
        <source>Companion</source>
        <translation>珠联璧合</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="295"/>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="738"/>
        <source>Search...</source>
        <translation>搜索...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="308"/>
        <source>Return...</source>
        <translation>返回...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="272"/>
        <source>Effects</source>
        <translation>配音</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="353"/>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="366"/>
        <source>&lt;font color=#FFFF33&gt;This general is hidden&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;该人物被隐藏， 不会出现在选将列表中&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="383"/>
        <source>&lt;font color=#FFFF33&gt;This is an Lua extension&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;该包为Lua扩展包&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="473"/>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="493"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="538"/>
        <source>Copy lines</source>
        <translation>复制台词</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="580"/>
        <source>Death</source>
        <translation>阵亡</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="592"/>
        <source>TouhouSatsu Design Team</source>
        <translation>东方杀设计组</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="600"/>
        <source>Temporarily None</source>
        <translation>暂无</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="734"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="734"/>
        <source>No generals are found</source>
        <translation>未找到符合要求的人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.ui" line="39"/>
        <source>Mode</source>
        <translation>模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="267"/>
        <source>Identity mode</source>
        <translation>身份模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="268"/>
        <source>Hegemony mode</source>
        <translation>国战模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="690"/>
        <source>Transfigure</source>
        <translation>变身</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="691"/>
        <source>Replace the head general or the deputy general?</source>
        <translation>要替换主将还是副将？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="692"/>
        <source>Head general</source>
        <translation>主将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="693"/>
        <source>Deputy general</source>
        <translation>副将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="697"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="724"/>
        <source>This general belongs to the other mode and cannot be used here</source>
        <translation>该武将属于另一模式，无法在当前模式使用</translation>
    </message>
</context>
<context>
    <name>GeneralSearch</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="26"/>
        <source>Search...</source>
        <translation>搜索...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="42"/>
        <source>Include hidden generals</source>
        <translation>包含隐藏人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="46"/>
        <source>Nickname</source>
        <translation>称号</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="48"/>
        <source>&lt;font color=#FFFF33&gt;Input characters included by the nickname. '?' and '*' is available. Every nickname meets the condition if the line is empty.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;输入人物称号，可以使用'?'与'*'通配符&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="53"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="54"/>
        <source>&lt;font color=#FFFF33&gt;Input characters included by the name. '?' and '*' is available. Every name meets the condition if the line is empty.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;输入人物名，可以使用'?'与'*'通配符&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="59"/>
        <source>MaxHp Min</source>
        <translation>体力上限（最小值）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="60"/>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="62"/>
        <source>&lt;font color=#FFFF33&gt;Set lowerlimit and upperlimit of max HP. 0 ~ 0 meets all conditions.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;设置人物体力上限范围，若最小值与最大值均为0则所有人物符合条件（若最大值小于最小值，则按最小值计算）&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="61"/>
        <source>MaxHp Max</source>
        <translation>体力上限（最大值）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="77"/>
        <source>Gender</source>
        <translation>性别</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="78"/>
        <source>&lt;font color=#FFFF33&gt;Select genders. Every gender meets the condition if none is selected.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;选择人物性别，若未选择任何性别则所有性别均符合条件&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="84"/>
        <source>Male</source>
        <translation>男性</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="89"/>
        <source>Female</source>
        <translation>女性</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="94"/>
        <source>NoGender</source>
        <translation>无性别</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="112"/>
        <source>Kingdoms</source>
        <translation>势力</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="113"/>
        <source>&lt;font color=#FFFF33&gt;Select kingdoms. Every kingdom meets the condition if none is selected.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;选择人物势力，若未选择任何势力则所有势力均符合条件&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="139"/>
        <source>Packages</source>
        <translation>包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="140"/>
        <source>&lt;font color=#FFFF33&gt;Select packages. Every package meets the condition if none is selected.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;选择人物包，若未选择任何包则所有包均符合条件&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="145"/>
        <source>Select All</source>
        <translation>全选</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="147"/>
        <source>Unselect All</source>
        <translation>全不选</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="186"/>
        <source>Clear</source>
        <translation>清除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="187"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="47"/>
        <source>Search general</source>
        <translation>搜索武将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="70"/>
        <source>Keyword</source>
        <translation>关键词</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="71"/>
        <source>&lt;font color=#FFFF33&gt;Part of a name, title, romaji, alias or pinyin is enough. '?' and '*' are available as wildcards.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;输入名称、称号、罗马字、别名或拼音的一部分即可，可使用'?'与'*'通配符&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="75"/>
        <source>Name, title, romaji, alias or pinyin</source>
        <translation>名称、称号、罗马字、别名或拼音</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="79"/>
        <source>More options</source>
        <translation>更多条件</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="138"/>
        <source>MaxHp</source>
        <translation>体力上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="143"/>
        <source>0 means unlimited</source>
        <translation>0 表示不限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="328"/>
        <source>Search results: %1</source>
        <translation>共 %1 名武将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/generaloverview.cpp" line="1189"/>
        <source>Search results</source>
        <translation>筛选结果</translation>
    </message>
</context>
<context>
    <name>MainWindow</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="14"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="108"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="218"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1159"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1163"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1166"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1171"/>
        <source>TouhouSatsu</source>
        <translation>东方杀</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="28"/>
        <source>Game</source>
        <translation>游戏</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="38"/>
        <source>Tools</source>
        <translation>工具</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="60"/>
        <source>Help</source>
        <translation>帮助</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="75"/>
        <source>View</source>
        <translation>视图</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="86"/>
        <source>Cheat</source>
        <translation>作弊</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="101"/>
        <source>Exit</source>
        <translation>退出</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="113"/>
        <source>Configure</source>
        <translation>配置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="118"/>
        <source>Start server</source>
        <translation>启动服务器</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="121"/>
        <source>Ctrl+S</source>
        <translation>Ctrl+S</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="126"/>
        <source>Start game</source>
        <translation>启动游戏</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="129"/>
        <source>Ctrl+G</source>
        <translation>Ctrl+G</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="134"/>
        <source>General overview</source>
        <translation>人物一览</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="137"/>
        <source>Ctrl+E</source>
        <translation>Ctrl+E</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="142"/>
        <source>About</source>
        <translation>关于</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="147"/>
        <source>Card overview</source>
        <translation>卡牌一览</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="150"/>
        <source>Ctrl+R</source>
        <translation>Ctrl+R</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="158"/>
        <source>Enable hotkey</source>
        <translation>启用热键</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="163"/>
        <source>About Qt</source>
        <translation>关于 Qt</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="171"/>
        <source>View Discarded</source>
        <translation>查看弃牌堆</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="174"/>
        <source>Ctrl+D</source>
        <translation>Ctrl+D</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="182"/>
        <source>View distance</source>
        <translation>查看距离</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="185"/>
        <source>Ctrl+I</source>
        <translation>Ctrl+I</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="193"/>
        <source>Server information</source>
        <translation>服务器信息</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="198"/>
        <source>Replay</source>
        <translation>战局重放</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="206"/>
        <source>Save battle record</source>
        <translation>保存战斗记录</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="211"/>
        <source>Fullscreen</source>
        <translation>全屏</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="214"/>
        <source>Alt+Return</source>
        <translation>Alt+Return</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="219"/>
        <source>Show/Hide menu</source>
        <translation>显示/隐藏菜单</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="222"/>
        <source>Alt+M</source>
        <translation>Alt+M</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="230"/>
        <source>Surrender</source>
        <translation>投降</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="235"/>
        <source>Minimize to system tray</source>
        <translation>最小化到系统托盘</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="238"/>
        <source>Alt+S</source>
        <translation>Alt+S</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="243"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="858"/>
        <source>Role assign table</source>
        <translation>身份分配表</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="248"/>
        <source>Broadcast ...</source>
        <translation>广播 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="256"/>
        <source>Damage maker</source>
        <translation>伤害制造器</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="261"/>
        <source>Death note ...</source>
        <translation>死亡笔记 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="266"/>
        <source>Revive wand ...</source>
        <translation>复活魔杖 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="271"/>
        <source>PC Console Start</source>
        <translation>单机启动</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="276"/>
        <source>Replay file convert ...</source>
        <translation>重放文件格式转换 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="281"/>
        <source>View ban list</source>
        <translation>查看禁选表</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="286"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1102"/>
        <source>About fmod</source>
        <translation>关于 fmod</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="291"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1124"/>
        <source>About Lua</source>
        <translation>关于 Lua</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="296"/>
        <source>Execute script at server side ...</source>
        <translation>在服务器端执行脚本 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="301"/>
        <source>Record analysis</source>
        <translation>录像数据分析</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="306"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1144"/>
        <source>About GPLv3</source>
        <translation>关于 GPLv3</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="314"/>
        <source>Never nullify my trick</source>
        <translation>不无懈自己的单体锦囊</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="319"/>
        <source>Acknowledgement</source>
        <translation>鸣谢</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="324"/>
        <source>About Us</source>
        <translation>关于我们</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.ui" line="329"/>
        <source>Download/Update contents</source>
        <translation>下载/更新内容</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="218"/>
        <source>Are you sure to exit?</source>
        <translation>确定要退出?</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="234"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="258"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="289"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="903"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="932"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="234"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="932"/>
        <source>Can not start server!</source>
        <translation>不能启动服务器!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="258"/>
        <source>Client MOD name is not same as the server!</source>
        <translation>客户端的 MOD 名称与服务器的不同!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="271"/>
        <source>Server version is %1, client version is %2 &lt;br/&gt;</source>
        <translation>服务器的版本是 %1，客户端的版本是 %2 &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="273"/>
        <source>Your client version is older than the server's, please update it &lt;br/&gt;</source>
        <translation>你的客户端的版本低于服务器的版本，请更新 &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="275"/>
        <source>The server version is older than your client version, please ask the server to update&lt;br/&gt;</source>
        <translation>服务器的版本低于你的客户端版本，请要求服务器去更新 &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="278"/>
        <source>Enable auto update from the config dialog, and restart the game to check update.</source>
        <translation>在配置对话框中启用自动更新，然后重启游戏来检查更新。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="281"/>
        <source>An error occurred when parsing update info. Please restart the game and retry auto updating.</source>
        <translation>在解析自动更新信息时发生错误，请重启游戏并重试自动更新。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="283"/>
        <source>Please restart the game and try auto updating.</source>
        <translation>请重启游戏尝试自动更新。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="285"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1166"/>
        <source>Please wait a minute for downloading update info.</source>
        <translation>请稍等，正在检查更新。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="287"/>
        <source>It seems like your version is the latest version. Either the server is using a test version, or auto updater is not up-to-date.</source>
        <translation>看起来您的版本是最新版本。有可能服务器使用的是测试版，也有可能自动更新本身不是最新版。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="399"/>
        <source>Select a reply file</source>
        <translation>请选择重放文件</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="399"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="945"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="977"/>
        <source>Pure text replay file (*.txt);; Image replay file (*.png)</source>
        <translation>纯文本重放文件 (*.txt);; 图像重放文件 (*.png)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="436"/>
        <source>an unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="438"/>
        <source>This replay was recorded by build %1. Converting it for this client...</source>
        <translation>这份录像录制于 %1 版本，正在转换为当前客户端的格式……</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="439"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="440"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="469"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="482"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="494"/>
        <source>Watch replay</source>
        <translation>战局重放</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="470"/>
        <source>This replay comes from build %1 and could not be converted, so it will be played as it is.</source>
        <translation>这份录像来自 %1 版本，无法转换，将按原样播放。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="477"/>
        <source> (converted)</source>
        <translation>（已转换）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="483"/>
        <source>This replay was converted for this build. Save a copy of the converted record?</source>
        <translation>这份录像已转换为当前版本的格式，是否另存一份？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="488"/>
        <source>Save converted replay</source>
        <translation>保存转换后的录像</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="489"/>
        <source>Text replay file (*.txt)</source>
        <translation>文本录像 (*.txt)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="495"/>
        <source>Could not save the converted record to %1.</source>
        <translation>无法把转换后的录像保存到 %1。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="522"/>
        <source>Network error</source>
        <translation>网络错误</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="677"/>
        <source>Disciples dressed in blue, my heart worries for you. You are the cause, of this song without pause</source>
        <translation>青青子衿 悠悠我心 但为君故 沉吟至今</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="681"/>
        <source>"A Short Song" by Cao Cao</source>
        <translation>曹操《短歌行》</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="690"/>
        <source>This is the open source clone of the popular &lt;b&gt;Sanguosha&lt;/b&gt; game,totally written in C++ Qt GUI framework &lt;br /&gt;</source>
        <translation>这是游卡&lt;b&gt;三国杀&lt;/b&gt;的开源克隆，使用 C++ Qt GUI 框架 &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="701"/>
        <source>Current version: %1 %2 (%3)&lt;br/&gt;</source>
        <translation>当前版本: %1 %2 (%3)&lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="705"/>
        <source>Compilation time: %1 %2 &lt;br/&gt;</source>
        <translation>编译时间: %1 %2 &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="708"/>
        <source>Source code: &lt;a href='%1' style = "color:#0072c1; "&gt;%1&lt;/a&gt; &lt;br/&gt;</source>
        <translation>源代码: &lt;a href='%1' style = "color:#0072c1; "&gt;%1&lt;/a&gt; &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="711"/>
        <source>Forum: &lt;a href='%1' style = "color:#0072c1; "&gt;%1&lt;/a&gt; &lt;br/&gt;</source>
        <translation>论坛: &lt;a href='%1' style = "color:#0072c1; "&gt;%1&lt;/a&gt; &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="713"/>
        <source>About QSanguosha</source>
        <translation>关于 QSanguosha</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="718"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="862"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="916"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1106"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1128"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1148"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="786"/>
        <source>Show main window</source>
        <translation>显示主窗口</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="800"/>
        <source>Game is minimized</source>
        <translation>游戏已经最小化到系统托盘</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="810"/>
        <source>Count</source>
        <translation>人数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="810"/>
        <source>Lord</source>
        <translation>主公</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="810"/>
        <source>Loyalist</source>
        <translation>忠臣</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="810"/>
        <source>Rebel</source>
        <translation>反贼</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="810"/>
        <source>Renegade</source>
        <translation>内奸</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="837"/>
        <source> (double renegade)</source>
        <translation> (双内奸)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="841"/>
        <source> (no renegade)</source>
        <translation> (无内奸)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="845"/>
        <source> (single renegade)</source>
        <translation> (单内奸)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="903"/>
        <source>Server is not started yet!</source>
        <translation>服务器尚未启动!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="944"/>
        <source>Please select a replay file</source>
        <translation>请选择一个重放文件</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="977"/>
        <source>Load replay record</source>
        <translation>载入录像记录</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="983"/>
        <source>Record Analysis</source>
        <translation>录像数据分析</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>ScreenName</source>
        <translation>玩家</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>General</source>
        <translation>人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>Role</source>
        <translation>身份</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>Living</source>
        <translation>存活</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>WinOrLose</source>
        <translation>胜负</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>TurnCount</source>
        <translation>回合</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>Recover</source>
        <translation>回血</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>Damage</source>
        <translation>伤害</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="995"/>
        <source>Damaged</source>
        <translation>受伤</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="996"/>
        <source>Kill</source>
        <translation>击杀</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1023"/>
        <source>Alive</source>
        <translation>存活</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1023"/>
        <source>Dead</source>
        <translation>阵亡</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1028"/>
        <source>Win</source>
        <translation>胜</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1028"/>
        <source>Lose</source>
        <translation>负</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1056"/>
        <source>Packages:</source>
        <translation>人物包：</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1059"/>
        <source>GameMode:</source>
        <translation>游戏模式：</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1062"/>
        <source>ServerOptions:</source>
        <translation>服务器选项：</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1069"/>
        <source>Chat Information:</source>
        <translation>聊天信息：</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1092"/>
        <source>FMOD is a proprietary audio library made by Firelight Technologies</source>
        <translation>FMOD 是由 Firelight Technologies 出品的专有音频库</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1096"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1119"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1142"/>
        <source>Official site: &lt;a href='%1' style = "color:#0072c1; "&gt;%1&lt;/a&gt; &lt;br/&gt;</source>
        <translation>官方网站: &lt;a href='%1' style = "color:#0072c1; "&gt;%1&lt;/a&gt; &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1099"/>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1121"/>
        <source>Current version %1 &lt;br/&gt;</source>
        <translation>当前版本 %1 &lt;br/&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1115"/>
        <source>Lua is a powerful, fast, lightweight, embeddable scripting language.</source>
        <translation>Lua 是一种强大的，快速的，轻量级，可嵌入的脚本语言.</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1137"/>
        <source>The GNU General Public License is the most widely used free software license, which guarantees end users the freedoms to use, study, share, and modify the software.</source>
        <translation>GNU 通用公共许可协议（简称GNU GPL或GPL），是一个广泛被使用的自由软件许可证条款，它确保了广大用户自由地使用、学习、共享或修改软件。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1159"/>
        <source>Please enable auto update, restart the game and retry.</source>
        <translation>请启用自动更新，然后重启游戏并重新尝试。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1163"/>
        <source>Please restart the game and retry.</source>
        <translation>请重启游戏重新尝试。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/mainwindow.cpp" line="1171"/>
        <source>An error occurred when parsing update info. Please restart the game and retry.</source>
        <translation>在解析自动更新信息时发生错误，请重启游戏并重试。</translation>
    </message>
</context>
<context>
    <name>NativeClientSocket</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/util/nativesocket.cpp" line="150"/>
        <source>Connection was refused or timeout</source>
        <translation>连接被拒绝或超时</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/util/nativesocket.cpp" line="153"/>
        <source>Remote host close this connection</source>
        <translation>远程主机已关闭此次连接</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/util/nativesocket.cpp" line="156"/>
        <source>Host not found</source>
        <translation>未找到主机</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/util/nativesocket.cpp" line="159"/>
        <source>Socket access error</source>
        <translation>套接字访问错误</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/util/nativesocket.cpp" line="164"/>
        <source>Unknown error</source>
        <translation>未知错误</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/util/nativesocket.cpp" line="168"/>
        <source>Connection failed, error code = %1
 reason:
 %2</source>
        <translation>连接失败, 错误代码 = %1
原因:
 %2</translation>
    </message>
</context>
<context>
    <name>Player</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/player.cpp" line="1612"/>
        <source>Invalidated</source>
        <translation>无效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/player.cpp" line="1617"/>
        <source>&lt;font color=%1&gt;No skills&lt;/font&gt;</source>
        <translation>&lt;font color=%1&gt;无技能&lt;/font&gt;</translation>
    </message>
</context>
<context>
    <name>PlayerCardBox</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/playercardbox.cpp" line="67"/>
        <source>%1: please choose %2's card</source>
        <translation>%1：请选择 %2 的一张卡牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/playercardbox.cpp" line="199"/>
        <source>Handcard area</source>
        <translation>手牌区</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/playercardbox.cpp" line="203"/>
        <source>Equip area</source>
        <translation>装备区</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/playercardbox.cpp" line="207"/>
        <source>Judging area</source>
        <translation>判定区</translation>
    </message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/util.cpp" line="84"/>
        <location filename="../TouhouSatsu-dev/src/server/generalselector.cpp" line="16"/>
        <source>Lua script error</source>
        <translation>Lua 脚本错误</translation>
    </message>
</context>
<context>
    <name>QSanSelectableItem</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/QSanSelectableItem.cpp" line="35"/>
        <source>Can not load image %1[%2], error string is %3</source>
        <translation>不能载入图片文件 %1[%2]，错误字符串是 %3</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/QSanSelectableItem.cpp" line="36"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
</context>
<context>
    <name>RecAnalysis</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/record-analysis.cpp" line="70"/>
        <source>RandomSeats</source>
        <translation>随机座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/record-analysis.cpp" line="72"/>
        <source>EnableCheat</source>
        <translation>开启作弊</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/record-analysis.cpp" line="74"/>
        <source>FreeChoose</source>
        <translation>启用自由选将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/record-analysis.cpp" line="76"/>
        <source>Enable2ndGeneral</source>
        <translation>开启双将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/record-analysis.cpp" line="78"/>
        <source>EnableSame</source>
        <translation>启用同将模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/record-analysis.cpp" line="80"/>
        <source>EnableBasara</source>
        <translation>启用暗将模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/record-analysis.cpp" line="82"/>
        <source>EnableHegemony</source>
        <translation>启用国战模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/record-analysis.cpp" line="84"/>
        <source>EnableAI</source>
        <translation>开启AI</translation>
    </message>
</context>
<context>
    <name>RoleAssignDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="19"/>
        <source>Assign roles and seats</source>
        <translation>自由分配身份和座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="53"/>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="60"/>
        <source>Lord</source>
        <translation>主公</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="54"/>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="58"/>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="63"/>
        <source>Rebel</source>
        <translation>反贼</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="57"/>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="61"/>
        <source>Loyalist</source>
        <translation>忠臣</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="62"/>
        <source>Renegade</source>
        <translation>内奸</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="66"/>
        <source>Move up</source>
        <translation>移上</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="67"/>
        <source>Move down</source>
        <translation>移下</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="68"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="69"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="121"/>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="125"/>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="130"/>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="147"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="121"/>
        <source>The first or fourth assigned role must be loyalist!</source>
        <translation>1号位或4号位必须是忠臣!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="125"/>
        <source>The second or third assigned role must be rebel!</source>
        <translation>2号位或3号位必须是反贼!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="130"/>
        <source>The first assigned role must be lord!</source>
        <translation>1号位必须是主公!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/roleassigndialog.cpp" line="147"/>
        <source>The roles that you assigned do not comform with the current game mode</source>
        <translation>你所分配的身份不符合当前游戏的身份设置</translation>
    </message>
</context>
<context>
    <name>Room</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="2933"/>
        <source>disconnected</source>
        <translation>断开</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="2956"/>
        <source>&lt;font color=#000000&gt;Player &lt;b&gt;%1&lt;/b&gt; left the game&lt;/font&gt;</source>
        <translation>&lt;font color=#000000&gt;玩家 %1 离开了游戏&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="3202"/>
        <source>This server is limited to add robot. YOU CAN ONLY ADD ROBOT USING "Fill Robots".</source>
        <translation>这个服务器启用了限制添加电脑。&lt;b&gt;只允许使用“补全所有电脑”来添加电脑&lt;/b&gt;。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="3225"/>
        <source>Computer %1</source>
        <translation>电脑 %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="3229"/>
        <source>Hello, I'm a robot</source>
        <translation>大家好，我是一个机器人</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="3239"/>
        <source>This server is limited to add robot. Please ensure that the number of players is more than 4 and there is more than a half human players.</source>
        <translation>这个服务器启用了限制添加电脑。请确定本模式人数大于4并且存在一半以上的真人玩家。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="3289"/>
        <source>&lt;font color=#EEB422&gt;Player &lt;b&gt;%1&lt;/b&gt; joined the game&lt;/font&gt;</source>
        <translation>&lt;font color=#EEB422&gt;玩家 &lt;b&gt;%1&lt;/b&gt; 加入了游戏&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="3907"/>
        <source>You are muted while spectating a player who does not allow viewer speech.</source>
        <translation>你正在观战一名不允许观战者发言的玩家，暂时无法发言。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="4032"/>
        <source>Unable to parse player</source>
        <translation>不可分析的玩家</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="4034"/>
        <source>Server is not waiting for reply from %1</source>
        <translation>服务器无法获取 %1 的响应</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="4036"/>
        <source>Reply command should be %1 instead of %2</source>
        <translation>应答指令应为 %1 而不是 %2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="4038"/>
        <source>Reply serial should be %1 instead of %2</source>
        <translation>玩家序号应为 %1 而不是 %2</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="5491"/>
        <source>You cannot use free spectate while your character may still be revived.</source>
        <translation>你的角色仍有可能复活，无法使用自由观战功能。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="6219"/>
        <source>Card cannot be parsed:
 %1</source>
        <translation>卡牌字符串无法解析:
 %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/room.cpp" line="7739"/>
        <source>&lt;font color=#EEB422&gt;The network delay of player &lt;b&gt;%1&lt;/b&gt; is %2 milliseconds.&lt;/font&gt;</source>
        <translation>&lt;font color=#EEB422&gt;玩家 &lt;b&gt;%1&lt;/b&gt; 的网络延迟为 %2 毫秒&lt;/font&gt;</translation>
    </message>
</context>
<context>
    <name>RoomScene</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="128"/>
        <source>Change general ...</source>
        <translation>修改人物 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="289"/>
        <source>Please enter text to chat ... </source>
        <translation>聊天请在此输入 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="310"/>
        <source>TouhouSatsu</source>
        <translation>东方杀</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="361"/>
        <source>Add a robot</source>
        <translation>添加一个电脑</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="367"/>
        <source>Fill robots</source>
        <translation>补全电脑</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="379"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3499"/>
        <source>Return to main menu</source>
        <translation>返回主菜单</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="390"/>
        <source>Paused ...</source>
        <translation>已暂停 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="406"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5156"/>
        <source>pindian</source>
        <translation>拼点</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1754"/>
        <source>Miscellaneous</source>
        <translation>工具菜单</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1756"/>
        <source>Private Piles</source>
        <translation>移出游戏牌堆</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1786"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4195"/>
        <source>Known cards</source>
        <translation>查看已知牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1797"/>
        <source>View in new dialog</source>
        <translation>在新窗口查看</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1811"/>
        <source>View distance</source>
        <translation>查看距离</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1813"/>
        <source>View Discard pile</source>
        <translation>查看弃牌堆</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1868"/>
        <source>Please choose a suit</source>
        <translation>请选择一种花色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1914"/>
        <source>Please choose a kingdom</source>
        <translation>请选择一个势力</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1944"/>
        <source>The order who first choose general</source>
        <translation>选择人物的顺序</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1946"/>
        <source>The order who first in turn</source>
        <translation>先手顺序</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1948"/>
        <source>Please select the order</source>
        <translation>请选择对应的阵营</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1949"/>
        <source>Warm</source>
        <translation>暖色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1951"/>
        <source>Cool</source>
        <translation>冷色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1975"/>
        <source>Select role in 3v3 mode</source>
        <translation>在 3v3 模式中选择身份</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1977"/>
        <source>Please select a role</source>
        <translation>请选择一个身份</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1984"/>
        <source>Warm leader</source>
        <translation>暖色主帅</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1985"/>
        <source>Warm guard</source>
        <translation>暖色前锋</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1986"/>
        <source>Cool leader</source>
        <translation>冷色主帅</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1987"/>
        <source>Cool guard</source>
        <translation>冷色前锋</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1989"/>
        <source>Leader of Team 1</source>
        <translation>第一队主帅</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1990"/>
        <source>Guard of Team 1</source>
        <translation>第一队前锋</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1991"/>
        <source>Leader of Team 2</source>
        <translation>第二队主帅</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1992"/>
        <source>Guard of Team 2</source>
        <translation>第二队前锋</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2005"/>
        <source>Abstain</source>
        <translation>弃权</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2020"/>
        <source>Please select the direction</source>
        <translation>请选择方向</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2024"/>
        <source>CW</source>
        <translation>顺时针</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2027"/>
        <source>CCW</source>
        <translation>逆时针</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2061"/>
        <source>Discarded pile</source>
        <translation>弃牌堆</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2613"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2621"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3718"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3729"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3740"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3755"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3770"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4770"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2613"/>
        <source>The OK button should be disabled when client is not active!</source>
        <translation>确定按钮在客户端非活动状态下是不能被禁用的!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="2621"/>
        <source>The OK button should be disabled when client is in executing dialog</source>
        <translation>确定按钮在客户端在执行对话框状态下是不能被禁用的</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3400"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3424"/>
        <source>&lt;font color='%1'&gt;---------- Game Finish ----------&lt;/font&gt;</source>
        <translation>&lt;font color='%1'&gt;---------- 游戏结束 ----------&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3407"/>
        <source>Standoff</source>
        <translation>平局</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3441"/>
        <source>Victory</source>
        <translation>胜利</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3441"/>
        <source>Failure</source>
        <translation>败北</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3443"/>
        <source>Winner(s)</source>
        <translation>胜利者</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3444"/>
        <source>Loser(s)</source>
        <translation>失败者</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3491"/>
        <source>Restart Game</source>
        <translation>重新开始</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3495"/>
        <source>Save record</source>
        <translation>保存记录</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3561"/>
        <source>Save replay record</source>
        <translation>保存重放记录</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3561"/>
        <source>Pure text replay file (*.txt);; Image replay file (*.png)</source>
        <translation>纯文本重放文件 (*.txt);; 图像重放文件 (*.png)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3696"/>
        <source>None</source>
        <translation>无</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3718"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3729"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3740"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3770"/>
        <source>This function is only allowed at your play phase!</source>
        <translation>此功能只能在自己的出牌阶段使用!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3755"/>
        <source>No victims now!</source>
        <translation>暂时没有阵亡者!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3760"/>
        <source>Reviving wand</source>
        <translation>复活魔杖</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3760"/>
        <source>Please select a player to revive</source>
        <translation>请选择要复活的角色</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3800"/>
        <source>General</source>
        <translation>人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3800"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3800"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3823"/>
        <source>Alive</source>
        <translation>存活</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3801"/>
        <source>Role</source>
        <translation>身份</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3803"/>
        <source>TurnCount</source>
        <translation>回合</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3804"/>
        <source>Recover</source>
        <translation>回血</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3804"/>
        <source>Damage</source>
        <translation>伤害</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3804"/>
        <source>Damaged</source>
        <translation>受伤</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3804"/>
        <source>Kill</source>
        <translation>击杀</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3805"/>
        <source>Handcards</source>
        <translation>手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3825"/>
        <source>Dead</source>
        <translation>阵亡</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3889"/>
        <source>Spade</source>
        <translation>黑桃</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3890"/>
        <source>Heart</source>
        <translation>红桃</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3891"/>
        <source>Club</source>
        <translation>草花</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3892"/>
        <source>Diamond</source>
        <translation>方片</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4024"/>
        <source>shown handcard %1</source>
        <translation>%1明置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4043"/>
        <source>Select skill</source>
        <translation>选择技能</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4125"/>
        <source>This room does not allow chatting!</source>
        <translation>本房间禁止聊天！</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4136"/>
        <source>&lt;font color='%1'&gt;[%2] said: %3 &lt;/font&gt;</source>
        <translation>&lt;font color='%1'&gt;[%2] 说: %3 &lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4322"/>
        <source>&lt;font color='%1'&gt;---------- Game Start ----------&lt;/font&gt;</source>
        <translation>&lt;font color='%1'&gt;---------- 游戏开始 ----------&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4756"/>
        <source>Server information</source>
        <translation>服务器信息</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4770"/>
        <source>You can only initiate a surrender poll at your play phase!</source>
        <translation>只有在你的出牌阶段才能请求投降!</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3073"/>
        <source>Automatically on trust after %1 consecutive timeouts.</source>
        <translation>连续 %1 次超时，已自动托管。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4774"/>
        <source>Surrender</source>
        <translation>投降</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="4774"/>
        <source>Are you sure to surrender ?</source>
        <translation>您真的要投降吗 ?</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5069"/>
        <source>Complete</source>
        <translation>完成</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5549"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5558"/>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5583"/>
        <source>Spectate</source>
        <translation>观战</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5550"/>
        <source>%1 does not allow viewers to speak. If you keep watching, you will not be able to speak until that player dies, the game ends, or the ban is lifted. Continue?</source>
        <translation>%1 不允许观战者发言。若继续观看，你将被禁言，直到该玩家死亡、本局结束或对方解除禁言。是否继续？</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5559"/>
        <source>Spectating cancelled. You are not watching %1.</source>
        <translation>已取消观看，你没有在观看 %1。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5568"/>
        <source>You are muted because %1 does not allow viewers to speak.</source>
        <translation>%1 不允许观战者发言，你已被禁言。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5569"/>
        <source>%1 lifted the mute on viewers.</source>
        <translation>%1 已解除对观战者的禁言。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5592"/>
        <source>%1 does not allow being spectated.</source>
        <translation>%1 不允许被观战。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5596"/>
        <source>%1 asked you to stop watching, so you cannot watch again for %2 more minute(s).</source>
        <translation>%1 已请你离开观战，你在 %2 分钟内不能再观看该玩家。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="5598"/>
        <source>%1 no longer allows you to watch, so you are back to your own view.</source>
        <translation>%1 已不再允许观战，你已回到自己的视角。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="1775"/>
        <source>Hand cards</source>
        <translation>手牌</translation>
    </message>
</context>
<context>
    <name>ScriptExecutor</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3576"/>
        <source>Script execution</source>
        <translation>脚本执行</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3578"/>
        <source>Please input the script that should be executed at server side:
 P = you, R = your room</source>
        <translation>请输入在服务器端要执行的脚本内容:
P = 你自己, R = 你所在的房间</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/roomscene.cpp" line="3587"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
</context>
<context>
    <name>Select3v3GeneralDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="790"/>
        <source>Select generals in extend 3v3 mode</source>
        <translation>选择在扩展 3v3 模式中启用的人物</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="796"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="853"/>
        <source>Check/Uncheck all</source>
        <translation>全部勾选或取消勾选</translation>
    </message>
</context>
<context>
    <name>Server</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1126"/>
        <source>%1 connected</source>
        <translation>%1 已连接</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1138"/>
        <source>Invalid signup string: %1</source>
        <translation>无效的登录字符串: %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1169"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1178"/>
        <source>reconnect username incorrect: %1</source>
        <translation>重连用户名不正确：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1184"/>
        <source>unimplemented operation: %1</source>
        <translation>未实现的操作： %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1191"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1199"/>
        <source>invalid operation: %1</source>
        <translation>无效操作：%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1203"/>
        <source>invalid operation: more than 2 parts</source>
        <translation>无效的操作：多于 2 部分</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1220"/>
        <source>Forbid the connection of address %1</source>
        <translation>禁止了地址 %1 的连接</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1241"/>
        <source>reconnect username not found: %1</source>
        <translation>重连用户名未找到：%1</translation>
    </message>
</context>
<context>
    <name>SecondGeneralDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="325"/>
        <source>Second general settings</source>
        <translation>双将设定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="327"/>
        <source>Max HP scheme</source>
        <translation>体力上限方案</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="329"/>
        <source>Sum - X</source>
        <translation>和减X</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="330"/>
        <source>Minimum</source>
        <translation>较小值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="331"/>
        <source>Maximum</source>
        <translation>较大值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="332"/>
        <source>Average</source>
        <translation>平均值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="340"/>
        <source>How the max HP of a two-general player is derived from the pair.</source>
        <translation>双将角色的体力上限如何由两名武将合成。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="347"/>
        <source>Add both max HP, then subtract X. Example: 4 and 3 give 7 - X.</source>
        <translation>两将上限相加，再减去 X。例：4 和 3 得 7 - X。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="348"/>
        <source>Use the lower max HP of the two. Example: 4 and 3 give 3.</source>
        <translation>取两将中较小的上限。例：4 和 3 得 3。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="349"/>
        <source>Use the higher max HP of the two. Example: 4 and 3 give 4.</source>
        <translation>取两将中较大的上限。例：4 和 3 得 4。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="350"/>
        <source>Use the average of the two max HP, rounded down. Example: 4 and 3 give 3.</source>
        <translation>两将上限之和取平均并向下取整。例：4 和 3 得 3。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="353"/>
        <source>Amount to subtract</source>
        <translation>减去的数值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="354"/>
        <source>The X above, from -5 to 12. 0 adds both values directly, a negative value adds even more.</source>
        <translation>即上面的 X，可填 -5 到 12。填 0 表示直接相加，负数表示相加后再加。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="360"/>
        <source>Awaken does not lower max HP</source>
        <translation>觉醒不扣上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="361"/>
        <source>With max HP 3 or less, an awaken skill no longer lowers it.</source>
        <translation>双将角色的体力上限不超过 3 时，觉醒技不再扣减上限。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="343"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="344"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="348"/>
        <source>Banned pairs...</source>
        <translation>双将组禁用…</translation>
    </message>
</context>
<context>
    <name>SecondGeneralPairDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="402"/>
        <source>Banned general pairs</source>
        <translation>双将组禁用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="407"/>
        <source>Add ...</source>
        <translation>添加…</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="408"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="408"/>
        <source>Clear</source>
        <translation>清空</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="411"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="412"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="456"/>
        <source>Please select two generals.</source>
        <translation>请选择两名武将。</translation>
    </message>
</context>
<context>
    <name>ServerDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="41"/>
        <source>Start server</source>
        <translation>启动服务器</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="44"/>
        <source>Basic</source>
        <translation>基本</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="45"/>
        <source>Game Package Selection</source>
        <translation>游戏包选择</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="46"/>
        <source>Advanced</source>
        <translation>高级</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="47"/>
        <source>Miscellaneous</source>
        <translation>其他选项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="66"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="296"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="301"/>
        <source> seconds</source>
        <translation> 秒</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="67"/>
        <source>No limit</source>
        <translation>没有限制</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="72"/>
        <source>Banlist ...</source>
        <translation>禁表 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="77"/>
        <source>Server name</source>
        <translation>服务器名</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="82"/>
        <source>Operation timeout</source>
        <translation>操作时间</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="92"/>
        <source>Disable Lua</source>
        <translation>禁用Lua扩展（重启后生效）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="94"/>
        <source>&lt;font color=#FFFF33&gt;The setting takes effect after reboot&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;此项设置保存后重启游戏方能生效&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="102"/>
        <source>General package</source>
        <translation>人物包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="103"/>
        <source>Card package</source>
        <translation>卡牌包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="116"/>
        <source>Select all</source>
        <translation>全选</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="117"/>
        <source>Check every package in this group</source>
        <translation>勾选本组内所有可用的包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="118"/>
        <source>Invert selection</source>
        <translation>反选</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="119"/>
        <source>Flip every package in this group</source>
        <translation>反转本组内所有可用包的勾选状态</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="166"/>
        <source>Arrange the seats randomly</source>
        <translation>随机安排座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="169"/>
        <source>Assign Latest General</source>
        <translation>新将优先进入选将框</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="172"/>
        <source>Enable cheat</source>
        <translation>启用作弊</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="173"/>
        <source>&lt;font color=#FFFF33&gt;This option enables the cheat menu&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;本选项启用作弊菜单&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="176"/>
        <source>Choose generals and cards freely</source>
        <translation>自由选择人物与卡牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="180"/>
        <source>Assign role and seat freely</source>
        <translation>自由分配身份和座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="184"/>
        <source>Assign only your own role</source>
        <translation>仅分配自己的身份</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="194"/>
        <source>Pile-swapping limitation</source>
        <translation>最大洗牌次数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="195"/>
        <source>&lt;font color=#FFFF33&gt;-1 means no limitations&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;-1表示无次数限制（虎牢关模式不生效）&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="200"/>
        <source>Without Lordskill</source>
        <translation>主公无主公技</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="203"/>
        <source>Enable SP Convert</source>
        <translation>同技能SP替换</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="210"/>
        <source>Upperlimit for gods</source>
        <translation>备选神将上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="211"/>
        <source>&lt;font color=#FFFF33&gt;-1 means that all gods may appear in your general chosen dialog!&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;-1表示所有神将都有可能出现在选框中&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="216"/>
        <source>Upperlimit for lord</source>
        <translation>主公选择上限（主公选将）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="217"/>
        <source>&lt;font color=#FFFF33&gt;-1 means that all lords are available&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;-1表示所有默认主公均会出现在选将列表中&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="234"/>
        <source>Forbid same IP with multiple connection</source>
        <translation>禁止同一个IP建立多个连接</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="237"/>
        <source>Disable chat</source>
        <translation>禁止聊天</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="240"/>
        <source>Record omniscient information</source>
        <translation>记录全场信息</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="241"/>
        <source>&lt;font color=#FFFF33&gt;Replays will contain every player's hand cards and roles. Use them for local review only and do not share them.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;录像将包含所有玩家的手牌与身份，仅建议用于本地复盘，请勿外传。&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="245"/>
        <source>Prevent maxhp being less than 3 for awaken skills</source>
        <translation>3体力上限触发觉醒技时不扣减上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="251"/>
        <source>Public IP or domain</source>
        <translation>公网 IP 或域名</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="253"/>
        <source>Detect my WAN IP</source>
        <translation>探测我的广域网IP</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="269"/>
        <source>Upperlimit for general</source>
        <translation>选将上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="272"/>
        <source>Upperlimit for non-lord</source>
        <translation>非主公选择上限（主公选将）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="273"/>
        <source>Upperlimit for landlord</source>
        <translation>地主选将上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="274"/>
        <source>Upperlimit for peasant</source>
        <translation>农民选将上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="277"/>
        <source>Address</source>
        <translation>地址</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="279"/>
        <source>Port</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="303"/>
        <source>Minimize the dialog when server runs</source>
        <translation>服务器运行时最小化到托盘</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="306"/>
        <source>Surrender at the time of Death</source>
        <translation>单机游戏阵亡后可立即认输</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="309"/>
        <source>Upperlimit for use time of luck card</source>
        <translation>手气卡使用次数上限</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="314"/>
        <source>Artificial intelligence</source>
        <translation>人工智能</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="319"/>
        <source>Enable AI</source>
        <translation>启用 AI</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="326"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="335"/>
        <source> millisecond</source>
        <translation> 毫秒</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="328"/>
        <source>Alter AI Delay After Death</source>
        <translation>场上只剩电脑时更改电脑延时</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="339"/>
        <source>Prohibit Blind Attack</source>
        <translation>禁止ai采取盲狙行为</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="340"/>
        <source>&lt;font color=#FFFF33&gt;ai will not blindly attack,if this is checked&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;勾选后，ai将不会进行盲狙&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="343"/>
        <source>Limit AI</source>
        <translation>限制添加机器人</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="344"/>
        <source>&lt;font color=#FFFF33&gt;Prohibit add AI when the player num is less than 4 and there is no more than a half of them are human&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;在游戏模式人数小于4或者真人玩家不多于一半的时候防止添加机器人&lt;/font&gt;</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="348"/>
        <source>AI delay</source>
        <translation>电脑延迟</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="350"/>
        <source>AI delay After Death</source>
        <translation>更改后的电脑延时</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="357"/>
        <source>Game start count down</source>
        <translation>游戏开始前倒计时</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="358"/>
        <source>Nullification count down</source>
        <translation>无懈可击时间</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="490"/>
        <source>1v1 options</source>
        <translation>1v1 选项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="497"/>
        <source>Classical</source>
        <translation>经典</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="509"/>
        <source>Rule option</source>
        <translation>规则设置</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="518"/>
        <source>3v3 options</source>
        <translation>3v3 选项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="524"/>
        <source>Extension mode</source>
        <translation>全扩3v3</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="525"/>
        <source>General selection ...</source>
        <translation>人物选择 ...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="530"/>
        <source>Exclude disasters</source>
        <translation>移除天灾卡牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="534"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="563"/>
        <source>Normal</source>
        <translation>普通</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="535"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="564"/>
        <source>Random</source>
        <translation>随机</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="536"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="565"/>
        <source>All roles</source>
        <translation>全身份</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="548"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="575"/>
        <source>Role choose</source>
        <translation>身份选择</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="558"/>
        <source>XMode options</source>
        <translation>血战到底模式选项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="581"/>
        <source>Hegemony options</source>
        <translation>国战模式选项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="586"/>
        <source>Not Used</source>
        <translation>不使用奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="587"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="596"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="603"/>
        <source>Instant</source>
        <translation>立刻结算奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="588"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="597"/>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="604"/>
        <source>Postponed</source>
        <translation>延迟结算奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="610"/>
        <source>As Usual</source>
        <translation>通常</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="611"/>
        <source>Always draw 3</source>
        <translation>始终摸3张</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="617"/>
        <source>First Show Reward</source>
        <translation>首亮奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="618"/>
        <source>Companion Reward</source>
        <translation>珠联璧合奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="619"/>
        <source>Half HP Draw Reward</source>
        <translation>半血奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="620"/>
        <source>Careerist Kill Reward</source>
        <translation>野心家击杀他人奖励</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="628"/>
        <source>Role options</source>
        <translation>身份局选项</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="645"/>
        <source>Renegade Win with at Most Numbers of Royalists</source>
        <translation>内奸胜利需要存活忠臣数不大于</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="646"/>
        <source>Renegade Win with at Most Numbers of Rebels</source>
        <translation>内奸胜利需要存活反贼数不大于</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="654"/>
        <source>Game mode</source>
        <translation>游戏模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="712"/>
        <source>Setup...</source>
        <translation>设定...</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="758"/>
        <source>OK</source>
        <translation>确定</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="759"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="240"/>
        <source>Enable second general</source>
        <translation>双将模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="241"/>
        <source>Every player picks two generals; their skills are combined. Hegemony always uses two generals and cannot be switched off.</source>
        <translation>每名玩家选择两张武将牌，技能合并计算。国战固定双将，无法关闭。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="245"/>
        <source>Max HP scheme</source>
        <translation>体力上限方案</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="247"/>
        <source>Sum - X</source>
        <translation>和减X</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="248"/>
        <source>Minimum</source>
        <translation>较小值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="249"/>
        <source>Maximum</source>
        <translation>较大值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="250"/>
        <source>Average</source>
        <translation>平均值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="253"/>
        <source>Subtraction for scheme 0</source>
        <translation>方案 0 的减数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="254"/>
        <source>Second general settings...</source>
        <translation>双将设定…</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1022"/>
        <source>The general pool is not large enough for two generals: %1 generals available, %2 required.</source>
        <translation>人物包人数不足以支持双将：当前 %1 名武将，需要 %2 名。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Rule mode</source>
        <translation>规则模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Regular</source>
        <translation>常规</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Reform Mode</source>
        <translation>改革模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Renegade win condition</source>
        <translation>内奸胜利条件</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Reward for killing a loyalist</source>
        <translation>击杀忠臣奖惩</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Reward for killing a renegade</source>
        <translation>击杀内奸奖惩</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Or</source>
        <translation>或</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Draw cards</source>
        <translation>摸牌数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Recover HP</source>
        <translation>回复体力</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Killer loses HP for killing a renegade</source>
        <translation>击杀内奸的击杀者失去体力</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Rear-seat initial hand cards</source>
        <translation>后置位初始手牌</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Last seat</source>
        <translation>倒数第一</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>2nd from last</source>
        <translation>倒数第二</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>3rd from last</source>
        <translation>倒数第三</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>4th from last</source>
        <translation>倒数第四</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Only takes effect in Reform Mode with at least 4 players</source>
        <translation>仅改革模式且人数不少于4人时生效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Reform rules...</source>
        <translation>改革模式细则…</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Reform rules</source>
        <translation>改革模式细则</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Lord enhancement</source>
        <translation>主公增强</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>In the first round the lord gains the skill &quot;Destiny&quot;: after taking damage, you may draw 1 card, and the lord is not a legal target of delayed tricks.</source>
        <translation>第一轮主公获得技能「天命」：当你受到伤害后，你可以摸一张牌；且不是延时类锦囊的合法目标。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/server.cpp" line="1"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
</context>
<context>
    <name>ServerInfoWidget</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="118"/>
        <source>Server name</source>
        <translation>服务器名</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="119"/>
        <source>Address</source>
        <translation>地址</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="120"/>
        <source>Port</source>
        <translation>端口</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="121"/>
        <source>Game mode</source>
        <translation>游戏模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="122"/>
        <source>Player count</source>
        <translation>玩家人数</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="123"/>
        <source>2nd general mode</source>
        <translation>双将模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="124"/>
        <source>Same Mode</source>
        <translation>同将模式</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="125"/>
        <source>Max HP scheme</source>
        <translation>体力上限分配方案</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="126"/>
        <source>Random seat</source>
        <translation>随机座位</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="127"/>
        <source>Enable cheat</source>
        <translation>作弊功能</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="128"/>
        <source>Free choose</source>
        <translation>自由选将</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="129"/>
        <source>Enable AI</source>
        <translation>AI 功能</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="130"/>
        <source>Operation time</source>
        <translation>操作时间</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="131"/>
        <source>Extension packages</source>
        <translation>扩展包</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="135"/>
        <source>Lack</source>
        <translation>缺人</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="150"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="151"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="173"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="174"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="175"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="176"/>
        <source>Enabled</source>
        <translation>启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="150"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="151"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="173"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="174"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="175"/>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="176"/>
        <source>Disabled</source>
        <translation>未启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="156"/>
        <source>Sum - %1</source>
        <translation>和减%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="159"/>
        <source>Minimum</source>
        <translation>较小值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="162"/>
        <source>Maximum</source>
        <translation>较大值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="165"/>
        <source>Average</source>
        <translation>平均值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="169"/>
        <source>2nd general is disabled</source>
        <translation>双将未启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="179"/>
        <source>No limit</source>
        <translation>没有限制</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/client/clientstruct.cpp" line="181"/>
        <source>%1 seconds</source>
        <translation>%1 秒</translation>
    </message>
</context>
<context>
    <name>ServerPlayer</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/server/serverplayer.cpp" line="368"/>
        <source>Anonymous</source>
        <translation>匿名</translation>
    </message>
</context>
<context>
    <name>Settings</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/settings.cpp" line="80"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/settings.cpp" line="80"/>
        <source>Font file %1 could not be loaded!</source>
        <translation>不能载入字体文件 %1 !</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/settings.cpp" line="134"/>
        <source>Sanguosha-fans</source>
        <translation>三国杀fans</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/settings.cpp" line="135"/>
        <source>%1's server</source>
        <translation>%1的服务器</translation>
    </message>
</context>
<context>
    <name>Skill</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/core/skill.cpp" line="92"/>
        <source>this skill cannot preshow</source>
        <translation>此技能不可预亮</translation>
    </message>
</context>
<context>
    <name>StartScene</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="20"/>
        <source>TouhouSatsu QQ Qun: 384318315</source>
        <translation>东方杀 QQ群：384318315</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="108"/>
        <source>Your LAN address: %1, this address is available only for hosts that in the same LAN</source>
        <translation>你的局域网地址: %1, 这个地址仅对处于同于同一局域网的用户可用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="110"/>
        <source>Your loopback address %1, this address is available only for your host</source>
        <translation>你的回环地址是 %1，这个地址仅对你的本机有效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="112"/>
        <source>Your Hamachi address: %1, the address is available for users that joined the same Hamachi network</source>
        <translation>你的 Hamachi 地址为 %1， 这个地址对加入了同一网络的 Hamachi 用户有效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="114"/>
        <source>Your other address: %1, if this is a public IP, that will be available for all cases</source>
        <translation>你的其他地址：%1，如果这是一个公网 IP，那么对所有用户都有效</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="117"/>
        <source>Binding port number is %1</source>
        <translation>绑定的端口号: %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="118"/>
        <source>Game mode is %1</source>
        <translation>游戏模式为 %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="119"/>
        <source>Player count is %1</source>
        <translation>玩家人数为 %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="120"/>
        <source>There is no time limit</source>
        <translation>没有时间限制</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="120"/>
        <source>Operation timeout is %1 seconds</source>
        <translation>操作时间是 %1 秒</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="121"/>
        <source>Cheat is enabled</source>
        <translation>作弊功能已启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="121"/>
        <source>Cheat is disabled</source>
        <translation>作弊功能未启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="123"/>
        <source>Free choose is enabled</source>
        <translation>自由选将选牌 已启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="123"/>
        <source>Free choose is disabled</source>
        <translation>自由选将未启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="129"/>
        <source>Sum - %1</source>
        <translation>和减%1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="132"/>
        <source>Minimum</source>
        <translation>较小值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="135"/>
        <source>Maximum</source>
        <translation>较大值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="138"/>
        <source>Average</source>
        <translation>平均值</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="142"/>
        <source>Secondary general is enabled, max hp scheme is %1</source>
        <translation>双将模式已启用，体力上限分配方案是 %1</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="144"/>
        <source>Seconardary general is disabled</source>
        <translation>双将模式未启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="146"/>
        <source>Same Mode is enabled</source>
        <translation>同将模式已启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="146"/>
        <source>Same Mode is disabled</source>
        <translation>同将模式未启用</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="149"/>
        <source>This server is AI enabled, AI delay is %1 milliseconds</source>
        <translation>服务器启用了 AI，AI 的延迟是 %1 毫秒</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/startscene.cpp" line="151"/>
        <source>This server is AI disabled</source>
        <translation>此服务器尚未启用 AI</translation>
    </message>
</context>
<context>
    <name>TriggerOptionButton</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosetriggerorderbox.cpp" line="233"/>
        <source>%1 (use upon %2)</source>
        <translation>%1 (对 %2)</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/ui/choosetriggerorderbox.cpp" line="236"/>
        <source>%1 (of %2's)</source>
        <translation>%1 (响应 %2)</translation>
    </message>
</context>
<context>
    <name>UdpDetectorDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="338"/>
        <source>Detect available server's addresses at LAN</source>
        <translation>在局域网内探测可用的服务器地址</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/connectiondialog.cpp" line="339"/>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
</context>
<context>
    <name>UpdateDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="42"/>
        <source>Download/Update contents</source>
        <translation>下载/更新内容</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="55"/>
        <source>Update</source>
        <translation>更新</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="64"/>
        <source>Show Changelog</source>
        <translation>显示更新日志</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="73"/>
        <source>Current Version</source>
        <translation>当前版本</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="75"/>
        <source>Latest Version</source>
        <translation>最新版本</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="81"/>
        <source>Base Contents</source>
        <translation>本体</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="86"/>
        <source>Hero Skin</source>
        <translation>武将皮肤</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="90"/>
        <source>BGM</source>
        <translation>背景音乐</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="187"/>
        <source>New Version %1(%3) available.&lt;br /&gt;But we don't support auto-updating from %2 to %1 on this platform.&lt;br /&gt;Please download the full package by clicking "Update" button on the "Base Contents" column.</source>
        <translation>新版本 %1（%3）可用。&lt;br /&gt;但是在此平台上我们不支持从 %2 到 %1 的自动更新。&lt;br /&gt;请点击“本体”一栏的“更新”按钮下载完整包。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="195"/>
        <source>New Version %1(%3) available.&lt;br /&gt;We support auto-updating from %2 to %1 on this platform.&lt;br /&gt;Click "Update" button on the "Base Contents" column to update now.</source>
        <translation>新版本 %1（%3）可用。&lt;br /&gt;在此平台上我们支持从 %2 到 %1 的自动更新。&lt;br /&gt;请点击“本体”一栏的“更新”按钮开始更新。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="367"/>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="448"/>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="465"/>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="501"/>
        <source>Update Error</source>
        <translation>更新错误</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="367"/>
        <source>An error occurred when downloading packages.
URL is empty.</source>
        <translation>下载更新包失败。
路径为空。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="448"/>
        <source>An error occurred when downloading packages.
Cannot download the update script.</source>
        <translation>下载更新包失败。
无法下载更新脚本。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="465"/>
        <source>An error occurred when downloading packages.
Download pack checksum mismatch.</source>
        <translation>下载更新包失败。
更新包校验码不匹配。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="501"/>
        <source>An error occurred when downloading packages.
Cannot download the update pack.</source>
        <translation>下载更新包失败。
无法下载更新包。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="223"/>
        <source>An error occurred when downloading packages.
Cannot download %1.</source>
        <translation>下载更新包失败。
无法下载%1。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="232"/>
        <source>%1 has no signature file, so it cannot be trusted.</source>
        <translation>%1 没有签名文件，无法确认其可信，已放弃。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="242"/>
        <source>%1 failed signature verification and was discarded.</source>
        <translation>%1 签名校验失败，已丢弃。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="404"/>
        <source>An error occurred when downloading packages.
Cannot write the update script.</source>
        <translation>下载更新包失败。
无法写入更新脚本。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="417"/>
        <source>An error occurred when downloading packages.
Cannot write the update pack.</source>
        <translation>下载更新包失败。
无法写入更新包。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="438"/>
        <source>Cannot start lua.exe, so the update cannot be installed.</source>
        <translation>无法启动 lua.exe，更新无法安装。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="203"/>
        <source>the update script</source>
        <translation>更新脚本</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/updatedialog.cpp" line="204"/>
        <source>the update pack</source>
        <translation>更新包</translation>
    </message>
</context>
<context>
    <name>TeamShareDialog</name>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/teamsharedialog.cpp" line="18"/>
        <source>Team sharing</source>
        <translation>队友共享</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/teamsharedialog.cpp" line="20"/>
        <source>Share general candidates with teammates</source>
        <translation>共享选将池（队友可见彼此的候选）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/teamsharedialog.cpp" line="21"/>
        <source>Share hand cards with teammates</source>
        <translation>共享手牌（可查看队友手牌）</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/teamsharedialog.cpp" line="24"/>
        <source>Only teammates of the same side are affected. Every seat still chooses from its own candidates; clicking a teammate's candidate only recommends it to him.</source>
        <translation>共享选将池可以看见队友的选将，点击他的选将可以向他推荐。</translation>
    </message>
    <message>
        <location filename="../TouhouSatsu-dev/src/dialog/teamsharedialog.cpp" line="27"/>
        <source>With hand sharing on, right-click a teammate's avatar during the game to view his hand as large cards; close that view with the X in its top-right corner.</source>
        <translation>共享手牌可以知道队友的牌，右键队友来查看。</translation>
    </message>
</context>
<context>
    <name>Hotkeys</name>
    <message>
        <source>Play pane</source>
        <translation>出牌操作</translation>
    </message>
    <message>
        <source>Quick card selection</source>
        <translation>快速选牌</translation>
    </message>
    <message>
        <source>Interface</source>
        <translation>界面</translation>
    </message>
    <message>
        <source>Seat targeting</source>
        <translation>选择目标</translation>
    </message>
    <message>
        <source>Equipment slots</source>
        <translation>装备栏</translation>
    </message>
    <message>
        <source>Spectating</source>
        <translation>观战</translation>
    </message>
    <message>
        <source>Confirm</source>
        <translation>确定</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <source>Discard</source>
        <translation>弃牌</translation>
    </message>
    <message>
        <source>Previous card</source>
        <translation>上一张牌</translation>
    </message>
    <message>
        <source>Next card</source>
        <translation>下一张牌</translation>
    </message>
    <message>
        <source>Previous card quickly</source>
        <translation>快速上一张牌</translation>
    </message>
    <message>
        <source>Next card quickly</source>
        <translation>快速下一张牌</translation>
    </message>
    <message>
        <source>Show distance</source>
        <translation>显示距离</translation>
    </message>
    <message>
        <source>Select Slash</source>
        <translation>选择杀</translation>
    </message>
    <message>
        <source>Select Jink</source>
        <translation>选择闪</translation>
    </message>
    <message>
        <source>Select Peach</source>
        <translation>选择桃</translation>
    </message>
    <message>
        <source>Select Analeptic</source>
        <translation>选择酒</translation>
    </message>
    <message>
        <source>Select Equipments</source>
        <translation>选择装备</translation>
    </message>
    <message>
        <source>Select Weapon</source>
        <translation>选择武器</translation>
    </message>
    <message>
        <source>Select Armor</source>
        <translation>选择防具</translation>
    </message>
    <message>
        <source>Select Horses</source>
        <translation>选择坐骑</translation>
    </message>
    <message>
        <source>Select Tricks</source>
        <translation>选择锦囊</translation>
    </message>
    <message>
        <source>Select AOE Tricks</source>
        <translation>选择群体锦囊</translation>
    </message>
    <message>
        <source>Select Nullification</source>
        <translation>选择无懈可击</translation>
    </message>
    <message>
        <source>Select Snatch</source>
        <translation>选择顺手牵羊</translation>
    </message>
    <message>
        <source>Select Dismantlement</source>
        <translation>选择过河拆桥</translation>
    </message>
    <message>
        <source>Select Duel</source>
        <translation>选择决斗</translation>
    </message>
    <message>
        <source>Select Lightning</source>
        <translation>选择闪电</translation>
    </message>
    <message>
        <source>Select Indulgence</source>
        <translation>选择乐不思蜀</translation>
    </message>
    <message>
        <source>Select Supply Shortage</source>
        <translation>选择兵粮寸断</translation>
    </message>
    <message>
        <source>Choose skill</source>
        <translation>选择技能</translation>
    </message>
    <message>
        <source>Start sorting</source>
        <translation>开始整理</translation>
    </message>
    <message>
        <source>Reverse selection</source>
        <translation>反选</translation>
    </message>
    <message>
        <source>Arrange items</source>
        <translation>排列卡牌</translation>
    </message>
    <message>
        <source>Pause game</source>
        <translation>暂停游戏</translation>
    </message>
    <message>
        <source>Add a robot</source>
        <translation>添加机器人</translation>
    </message>
    <message>
        <source>Fill with robots</source>
        <translation>补满机器人</translation>
    </message>
    <message>
        <source>Toggle chat box</source>
        <translation>显示/隐藏聊天框</translation>
    </message>
    <message>
        <source>Select the local player</source>
        <translation>选择自己</translation>
    </message>
    <message>
        <source>Previous spectate target</source>
        <translation>上一个观战目标</translation>
    </message>
    <message>
        <source>Next spectate target</source>
        <translation>下一个观战目标</translation>
    </message>
    <message>
        <source>Select seat 1</source>
        <translation>选择座位 1</translation>
    </message>
    <message>
        <source>Select seat 2</source>
        <translation>选择座位 2</translation>
    </message>
    <message>
        <source>Select seat 3</source>
        <translation>选择座位 3</translation>
    </message>
    <message>
        <source>Select seat 4</source>
        <translation>选择座位 4</translation>
    </message>
    <message>
        <source>Select seat 5</source>
        <translation>选择座位 5</translation>
    </message>
    <message>
        <source>Select seat 6</source>
        <translation>选择座位 6</translation>
    </message>
    <message>
        <source>Select seat 7</source>
        <translation>选择座位 7</translation>
    </message>
    <message>
        <source>Select seat 8</source>
        <translation>选择座位 8</translation>
    </message>
    <message>
        <source>Select seat 9</source>
        <translation>选择座位 9</translation>
    </message>
    <message>
        <source>Select equipment 1</source>
        <translation>选择装备 1</translation>
    </message>
    <message>
        <source>Select equipment 2</source>
        <translation>选择装备 2</translation>
    </message>
    <message>
        <source>Select equipment 3</source>
        <translation>选择装备 3</translation>
    </message>
    <message>
        <source>Select equipment 4</source>
        <translation>选择装备 4</translation>
    </message>
</context>
<context>
    <name>ReplayStatsDialog</name>
    <message>
        <source>Replay Win Rate Statistics</source>
        <translation>录像胜率统计</translation>
    </message>
    <message>
        <source>Change Folder...</source>
        <translation>更改文件夹...</translation>
    </message>
    <message>
        <source>Check the game modes to count. Each mode already includes its seat count.</source>
        <translation>勾选要统计的游戏模式。每个模式本身已包含人数。</translation>
    </message>
    <message>
        <source>Select All</source>
        <translation>全选</translation>
    </message>
    <message>
        <source>Clear</source>
        <translation>清空</translation>
    </message>
    <message>
        <source>Restore Defaults</source>
        <translation>恢复默认</translation>
    </message>
    <message>
        <source>Start Counting</source>
        <translation>开始统计</translation>
    </message>
    <message>
        <source>Replay folder: %1</source>
        <translation>录像文件夹：%1</translation>
    </message>
    <message>
        <source>Select the Replay Folder</source>
        <translation>选择录像文件夹</translation>
    </message>
    <message>
        <source>Please check at least one game mode to count.</source>
        <translation>请至少勾选一个要统计的游戏模式。</translation>
    </message>
    <message>
        <source>The replay folder does not exist:
%1</source>
        <translation>录像文件夹不存在：
%1</translation>
    </message>
    <message>
        <source>No replay files were found in:
%1</source>
        <translation>该文件夹中没有找到录像文件：
%1</translation>
    </message>
    <message>
        <source>Reading replay files...</source>
        <translation>正在读取录像文件...</translation>
    </message>
    <message>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <source>No finished games of the checked modes were found in this folder.</source>
        <translation>该文件夹中没有找到所选模式的已结束对局。</translation>
    </message>
    <message>
        <source>Data source:</source>
        <translation>数据源：</translation>
    </message>
    <message>
        <source>Saved replays (records)</source>
        <translation>已保存的录像（records）</translation>
    </message>
    <message>
        <source>Server winner logs (etc/winner)</source>
        <translation>服务端胜率日志（etc/winner）</translation>
    </message>
    <message>
        <source>Winner log folder: %1</source>
        <translation>胜率日志文件夹：%1</translation>
    </message>
    <message>
        <source>Select the Winner Log Folder</source>
        <translation>选择胜率日志文件夹</translation>
    </message>
    <message>
        <source>The winner log folder does not exist:
%1</source>
        <translation>胜率日志文件夹不存在：
%1</translation>
    </message>
    <message>
        <source>No winner log files were found in:
%1</source>
        <translation>该文件夹中没有找到胜率日志文件：
%1</translation>
    </message>
    <message>
        <source>Reading winner logs...</source>
        <translation>正在读取胜率日志...</translation>
    </message>
    <message>
        <source>No finished games of the checked modes were found in these winner logs.</source>
        <translation>这些胜率日志中没有找到所选模式的已结束对局。</translation>
    </message>
    <message>
        <source>%1 · %2 · %3 games · %4</source>
        <translation>%1 · %2 · %3 局 · %4</translation>
    </message>
    <message>
        <source>Delete</source>
        <translation>删除</translation>
    </message>
    <message>
        <source>Delete the selected saved result?
%1</source>
        <translation>确定删除这条已保存的统计吗？
%1</translation>
    </message>
    <message>
        <source>Open</source>
        <translation>打开</translation>
    </message>
    <message>
        <source>Open Saved Result</source>
        <translation>打开旧统计</translation>
    </message>
    <message>
        <source>Open the saved result instead of saving a duplicate?</source>
        <translation>是否直接打开旧统计，而不再重复保存？</translation>
    </message>
    <message>
        <source>Replays</source>
        <translation>录像</translation>
    </message>
    <message>
        <source>Saved results (double-click to open):</source>
        <translation>已保存的统计（双击打开）：</translation>
    </message>
    <message>
        <source>This result is identical to a saved result from %1.</source>
        <translation>本次读取结果与 %1 保存的统计完全相同。</translation>
    </message>
    <message>
        <source>Winner logs</source>
        <translation>胜者日志</translation>
    </message>
    <message>
        <source>Server game log (etc/winner/games.jsonl)</source>
        <translation>服务端对局日志（etc/winner/games.jsonl）</translation>
    </message>
    <message>
        <source>Game log folder: %1</source>
        <translation>对局日志文件夹：%1</translation>
    </message>
    <message>
        <source>Select the Game Log Folder</source>
        <translation>选择对局日志文件夹</translation>
    </message>
    <message>
        <source>The game log folder does not exist:
%1</source>
        <translation>对局日志文件夹不存在：
%1</translation>
    </message>
    <message>
        <source>No games.jsonl was found in:
%1</source>
        <translation>该文件夹中没有找到 games.jsonl：
%1</translation>
    </message>
    <message>
        <source>Reading game log...</source>
        <translation>正在读取对局日志...</translation>
    </message>
    <message>
        <source>No finished games of the checked modes were found in this game log.</source>
        <translation>该对局日志中没有找到所选模式的已结束对局。</translation>
    </message>
    <message>
        <source>Game log</source>
        <translation>对局日志</translation>
    </message>
</context>
<context>
    <name>ReplayStatsResultDialog</name>
    <message>
        <source>Win Rate Overview</source>
        <translation>胜率总览</translation>
    </message>
    <message>
        <source>Camp Win Rates</source>
        <translation>身份/势力胜率</translation>
    </message>
    <message>
        <source>General Win Rates</source>
        <translation>武将胜率</translation>
    </message>
    <message>
        <source>Version Comparison</source>
        <translation>版本对比</translation>
    </message>
    <message>
        <source>Hegemony Single General Win Rates</source>
        <translation>国战单将胜率</translation>
    </message>
    <message>
        <source>Hegemony Combo Win Rates</source>
        <translation>国战双将胜率</translation>
    </message>
    <message>
        <source>Single General</source>
        <translation>单将</translation>
    </message>
    <message>
        <source>Combo</source>
        <translation>双将</translation>
    </message>
    <message>
        <source>Export Flat CSV...</source>
        <translation>导出单表 CSV...</translation>
    </message>
    <message>
        <source>Export Excel...</source>
        <translation>导出 Excel...</translation>
    </message>
    <message>
        <source>Excel Workbook (*.xlsx)</source>
        <translation>Excel 工作簿 (*.xlsx)</translation>
    </message>
    <message>
        <source>All Versions</source>
        <translation>全部版本</translation>
    </message>
    <message>
        <source>Summary</source>
        <translation>汇总</translation>
    </message>
    <message>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <source>Hegemony Single General</source>
        <translation>国战单将</translation>
    </message>
    <message>
        <source>Hegemony Combo</source>
        <translation>国战双将</translation>
    </message>
    <message>
        <source>Lord &amp; Loyalists</source>
        <translation>主忠</translation>
    </message>
    <message>
        <source>Landlord</source>
        <translation>地主</translation>
    </message>
    <message>
        <source>Peasants</source>
        <translation>农民</translation>
    </message>
    <message>
        <source>%1 %2 (%3/%4)</source>
        <translation>%1 %2（%3/%4）</translation>
    </message>
    <message>
        <source>Folder: %1
%2 replay files scanned: %3 games counted, %4 draws, %5 incomplete files skipped.</source>
        <translation>录像文件夹：%1
共扫描 %2 个录像文件：统计 %3 局，平局 %4 局，跳过不完整文件 %5 个。</translation>
    </message>
    <message>
        <source>%1 (%2 games)</source>
        <translation>%1（%2 局）</translation>
    </message>
    <message>
        <source>%1: %2 games counted, %3 draws, %4 invalid records skipped.</source>
        <translation>%1：统计 %2 局，平局 %3 局，跳过无效记录 %4 条。</translation>
    </message>
    <message>
        <source>Game log folder: %1
Games counted: %2, draws: %3, invalid records skipped: %4.</source>
        <translation>对局日志文件夹：%1
统计 %2 局，平局 %3 局，跳过无效记录 %4 条。</translation>
    </message>
    <message>
        <source>Note: the server game log (etc/winner/games.jsonl) records every finished game once, with the real mode, every seat's true generals (including hidden hegemony generals), human/robot seats and the winner. All-robot games, very early surrenders and 1v1/1v3/XMode games are not recorded.</source>
        <translation>注：服务端对局日志（etc/winner/games.jsonl）由服务器每局写入一条，包含真实模式、每个座位的真实武将（含国战暗将）、真人/机器人标识和准确的胜负。纯机器人局、开局过早投降的局以及 1v1/1v3/XMode 不记录。</translation>
    </message>
    <message>
        <source>Game Log Folder</source>
        <translation>对局日志文件夹</translation>
    </message>
    <message>
        <source>Version filtering uses the version recorded for each game; older entries without a version are grouped as Unknown version.</source>
        <translation>版本筛选按每局记录的游戏版本划分；较早未记录版本的条目归入“未知版本”。</translation>
    </message>
    <message>
        <source>Winner logs do not record the game version; versions are assigned from each game&apos;s date using the release date of each version (games before the earliest known release or without a date are grouped as Unknown version).</source>
        <translation>胜者日志不记录游戏版本；版本按每局的日期与该版本的发布日期归入（最早已知版本之前的对局或没有日期的对局归为「未知版本」）。</translation>
    </message>
    <message>
        <source>Note: every player's client saves its own copy of the same game, so a network game played by several human players is counted once per copy. Replays also do not reliably record which seats were robots.</source>
        <translation>注：同一场对局中每个玩家的客户端都会各自保存一份录像，因此有多名真人玩家的联机对局会按录像份数重复统计。录像也无法可靠地分辨哪些座位是机器人。</translation>
    </message>
    <message>
        <source>%1: %2 replay files, %3 games counted, %4 draws, %5 incomplete files skipped.</source>
        <translation>%1：共 %2 个录像文件，统计 %3 局，平局 %4 局，跳过不完整文件 %5 个。</translation>
    </message>
    <message>
        <source>No finished games were found for this mode.</source>
        <translation>该模式下没有找到已结束的对局。</translation>
    </message>
    <message>
        <source>Win Rate by Camp</source>
        <translation>各阵营胜率</translation>
    </message>
    <message>
        <source>Camp</source>
        <translation>阵营</translation>
    </message>
    <message>
        <source>Games</source>
        <translation>场次</translation>
    </message>
    <message>
        <source>Wins</source>
        <translation>胜场</translation>
    </message>
    <message>
        <source>Win Rate</source>
        <translation>胜率</translation>
    </message>
    <message>
        <source>Win Rate by General</source>
        <translation>人物胜率</translation>
    </message>
    <message>
        <source>General</source>
        <translation>武将</translation>
    </message>
    <message>
        <source>By Role</source>
        <translation>身份明细</translation>
    </message>
    <message>
        <source>Export Win Rate Table</source>
        <translation>导出胜率表</translation>
    </message>
    <message>
        <source>CSV files (*.csv)</source>
        <translation>CSV 文件 (*.csv)</translation>
    </message>
    <message>
        <source>Cannot write %1:
%2</source>
        <translation>无法写入 %1：
%2</translation>
    </message>
    <message>
        <source>Replay Folder</source>
        <translation>录像文件夹</translation>
    </message>
    <message>
        <source>Exported At</source>
        <translation>导出时间</translation>
    </message>
    <message>
        <source>Mode</source>
        <translation>模式</translation>
    </message>
    <message>
        <source>Replay Files</source>
        <translation>录像文件数</translation>
    </message>
    <message>
        <source>Draws</source>
        <translation>平局</translation>
    </message>
    <message>
        <source>Skipped</source>
        <translation>跳过</translation>
    </message>
    <message>
        <source>Win rate table exported to:
%1</source>
        <translation>胜率表已导出到：
%1</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <source>Export CSV...</source>
        <translation>导出 CSV...</translation>
    </message>
    <message>
        <source>Replay Win Rate Statistics</source>
        <translation>录像胜率统计</translation>
    </message>
    <message>
        <source>Winner Log Folder</source>
        <translation>胜率日志文件夹</translation>
    </message>
    <message>
        <source>Log Files</source>
        <translation>日志文件</translation>
    </message>
    <message>
        <source>%1: %2 log files, %3 games counted, %4 draws, %5 invalid records skipped.</source>
        <translation>%1：共 %2 个日志文件，统计 %3 局，平局 %4 局，跳过无效记录 %5 条。</translation>
    </message>
    <message>
        <source>Winner log folder: %1
%2 winner log files scanned: %3 games counted, %4 draws, %5 invalid records skipped.</source>
        <translation>胜率日志文件夹：%1
共扫描 %2 个日志文件：统计 %3 局，平局 %4 局，跳过无效记录 %5 条。</translation>
    </message>
    <message>
        <source>Note: server winner logs only contain identity games and hegemony games, and robot seats are counted as well. Old hegemony entries where a multi-player winning side was logged as all losses are skipped as invalid. 03_1v2, 04_2v2 and low-seat games appear only once the server records them.</source>
        <translation>注：服务端胜率日志只记录身份局与国战，机器人座位也计入。旧版国战日志里多人获胜会被记成全败，这类记录已按无效跳过。03_1v2、04_2v2 和低人数局要等服务端开启记录后才会出现。</translation>
    </message>
    <message>
        <source>Version:</source>
        <translation>版本：</translation>
    </message>
    <message>
        <source>All versions</source>
        <translation>全部版本</translation>
    </message>
    <message>
        <source>Version: %1</source>
        <translation>版本：%1</translation>
    </message>
    <message>
        <source>Unknown version</source>
        <translation>未知版本</translation>
    </message>
    <message>
        <source>Win Rate by Version</source>
        <translation>各版本胜率</translation>
    </message>
    <message>
        <source>Version</source>
        <translation>版本</translation>
    </message>
    <message>
        <source>%1 Win Rate</source>
        <translation>%1胜率</translation>
    </message>
    <message>
        <source>Versions: %1</source>
        <translation>版本：%1</translation>
    </message>
    <message>
        <source>All</source>
        <translation>全部</translation>
    </message>
    <message>
        <source>Chinese Name</source>
        <translation>中文名</translation>
    </message>
    <message>
        <source>Chinese or English name</source>
        <translation>中文名或英文名</translation>
    </message>
    <message>
        <source>Click a column header to sort.</source>
        <translation>点击表头可排序</translation>
    </message>
    <message>
        <source>English Name</source>
        <translation>英文名</translation>
    </message>
    <message>
        <source>Filter:</source>
        <translation>筛选：</translation>
    </message>
    <message>
        <source>Identity</source>
        <translation>身份</translation>
    </message>
    <message>
        <source>No wins</source>
        <translation>0 胜</translation>
    </message>
    <message>
        <source>Pick Rate</source>
        <translation>出场率</translation>
    </message>
    <message>
        <source>Role Tendency</source>
        <translation>身份倾向</translation>
    </message>
    <message>
        <source>Search:</source>
        <translation>搜索：</translation>
    </message>
    <message>
        <source>Show only generals who appeared in this role.</source>
        <translation>只显示以该身份出场过的武将，并按该身份场次从高到低排列</translation>
    </message>
    <message>
        <source>Show only generals with at least this many games.</source>
        <translation>只显示总计场次不少于该数值的武将</translation>
    </message>
    <message>
        <source>Showing %1 of %2 generals</source>
        <translation>显示 %1 / %2 名武将</translation>
    </message>
    <message>
        <source>Total</source>
        <translation>总计</translation>
    </message>
    <message>
        <source>Total Games</source>
        <translation>总场次</translation>
    </message>
    <message>
        <source>Total games ≥</source>
        <translation>总计场次≥</translation>
    </message>
    <message>
        <source>Win Rate by Role</source>
        <translation>身份胜率</translation>
    </message>
    <message>
        <source>Chinese Combo</source>
        <translation>中文组合</translation>
    </message>
    <message>
        <source>Dual General Combos</source>
        <translation>双将组合</translation>
    </message>
    <message>
        <source>Earlier</source>
        <translation>以前</translation>
    </message>
    <message>
        <source>English Combo</source>
        <translation>英文组合</translation>
    </message>
    <message>
        <source>Faction</source>
        <translation>势力</translation>
    </message>
    <message>
        <source>Now</source>
        <translation>现在</translation>
    </message>
    <message>
        <source>Pairs count only the two generals held by the same seat in the same game; generals from different games are never combined.</source>
        <translation>双将组合只统计同一局内同一座位实际搭配的两个武将，不同局的武将不会拼接成组合。</translation>
    </message>
    <message>
        <source>Role games ≥</source>
        <translation>该身份场次≥</translation>
    </message>
    <message>
        <source>Show only generals who appeared in this role and sort by this role's games.</source>
        <translation>只显示以该身份出场过的武将，并按该身份场次从高到低排列</translation>
    </message>
    <message>
        <source>Showing %1 of %2 combos</source>
        <translation>显示 %1 / %2 个组合</translation>
    </message>
    <message>
        <source>Single-general stats count each general once per seat it appeared in.</source>
        <translation>单将统计按每个座位实际出场的武将各计一场（同座双将分别计入各自的单将战绩）。</translation>
    </message>
    <message>
        <source>Standard Lord</source>
        <translation>常备主</translation>
    </message>
    <message>
        <source>Show only generals that can be picked as the standard lord.</source>
        <translation>只显示可作为常备主的武将</translation>
    </message>
    <message>
        <source>When a role is selected, only generals with at least this many games in that role are shown.</source>
        <translation>选择身份后，只显示该身份场次不少于该数值的武将</translation>
    </message>
    <message>
        <source>Win Rate by Single General</source>
        <translation>单将胜率</translation>
    </message>
    <message>
        <source>to</source>
        <translation>至</translation>
    </message>
    <message>
        <source>Name, title, romaji, alias or pinyin</source>
        <translation>名称、称号、罗马字、别名或拼音</translation>
    </message>
    <message>
        <source>&lt;font color=#FFFF33&gt;Part of a name, title, romaji, alias or pinyin is enough. '?' and '*' are available as wildcards.&lt;/font&gt;</source>
        <translation>&lt;font color=#FFFF33&gt;输入名称、称号、罗马字、别名或拼音的一部分即可，可使用'?'与'*'通配符&lt;/font&gt;</translation>
    </message>
    <message>
        <source>Main Faction</source>
        <translation>主要势力</translation>
    </message>
    <message>
        <source>The faction this general was played as most often; its games and wins cover every faction it appeared as.</source>
        <translation>该武将出场次数最多的势力；场次、胜场与胜率为其以各势力出场时的合计。</translation>
    </message>
    <message>
        <source>The faction of the seat holding both generals.</source>
        <translation>该组合所在座位的势力。</translation>
    </message>
    <message>
        <source>Single-general stats count each general once per seat it appeared in; the faction column shows the faction it was played as most often.</source>
        <translation>单将统计按每个座位实际出场的武将各计一场（同座双将分别计入各自的单将战绩）；势力一列显示该武将出场次数最多的势力。</translation>
    </message>
    <message>
        <source>Pairs count only the two generals held by the same seat in the same game; generals from different games are never combined, and a pair wins together with its seat's faction.</source>
        <translation>双将组合只统计同一局内同一座位实际搭配的两个武将，不同局的武将不会拼接成组合；座位所在势力获胜时该组合计一胜。</translation>
    </message>
    <message>
        <source>Name, title, pinyin or alias</source>
        <translation>名称、称号、拼音或外号</translation>
    </message>
    <message>
        <source>Avg per Game</source>
        <translation>场均出场</translation>
    </message>
    <message>
        <source>Camp (identity or kingdom) the seats belong to; lord and loyalists are counted together.</source>
        <translation>座位所属的阵营（身份或势力）；主公与忠臣合并统计。</translation>
    </message>
    <message>
        <source>Finished games with a winner counted in this mode.</source>
        <translation>该模式下已分出胜负、计入统计的对局数。</translation>
    </message>
    <message>
        <source>Games won by this camp.</source>
        <translation>该阵营获胜的对局数。</translation>
    </message>
    <message>
        <source>Wins ÷ games.</source>
        <translation>胜场 ÷ 场次。</translation>
    </message>
    <message>
        <source>Romaji name recorded in replays; the search box also accepts titles, aliases and pinyin.</source>
        <translation>录像中记录的罗马字名称；搜索框同时支持称号、外号与拼音。</translation>
    </message>
    <message>
        <source>Chinese name from the current language pack.</source>
        <translation>当前语言包中的中文名。</translation>
    </message>
    <message>
        <source>Finished games in which this general appeared in a seat.</source>
        <translation>该武将作为某个座位的武将出场的已结束对局数。</translation>
    </message>
    <message>
        <source>Games in which this general's seat won.</source>
        <translation>该武将所在座位获胜的对局数。</translation>
    </message>
    <message>
        <source>Wins ÷ games; a general that appeared but never won shows 0%.</source>
        <translation>胜场 ÷ 场次；出场过但从未获胜显示 0%。</translation>
    </message>
    <message>
        <source>Two generals held by the same seat in the same game; the search box also accepts titles, aliases and pinyin of either general.</source>
        <translation>同一局内同一座位实际搭配的两个武将；搜索框支持任一武将的称号、外号与拼音。</translation>
    </message>
    <message>
        <source>Chinese names of the two generals.</source>
        <translation>两个武将的中文名。</translation>
    </message>
    <message>
        <source>The faction this combo was played as most often; its games and wins cover every faction it appeared as.</source>
        <translation>该组合出场次数最多的势力；场次、胜场与胜率为其以各势力出场时的合计。</translation>
    </message>
    <message>
        <source>Games in which one seat held exactly these two generals.</source>
        <translation>同一座位恰好持有这两个武将的对局数。</translation>
    </message>
    <message>
        <source>Games in which a seat holding this combo won with its faction.</source>
        <translation>持有该组合的座位所在势力获胜的对局数。</translation>
    </message>
    <message>
        <source>Wins ÷ games; a combo that appeared but never won shows 0%.</source>
        <translation>胜场 ÷ 场次；出场过但从未获胜显示 0%。</translation>
    </message>
    <message>
        <source>Columns</source>
        <translation>列显示</translation>
    </message>
    <message>
        <source>Show or hide whole column groups so the table fits a small screen.</source>
        <translation>整组显示或隐藏列，方便在小屏幕上完整查看表格。</translation>
    </message>
    <message>
        <source>Show All Columns</source>
        <translation>显示全部列</translation>
    </message>
    <message>
        <source>Standard Lord: ○ marks a general that can be picked as the lord; blank means it cannot.</source>
        <translation>常备主：○ 表示该武将可被选为主公，留空表示不是。</translation>
    </message>
    <message>
        <source>Avg per Game = the general's games ÷ all games of this mode. A hegemony game has 8 seats with up to 2 generals each, so values usually fall between 0 and 3 rather than being a share of games.</source>
        <translation>场均出场 = 该武将总场次 ÷ 该模式总局数。国战每局 8 个座位、每座最多 2 个武将，因此数值通常在 0–3 之间，不是出现在多少比例的对局中。</translation>
    </message>
    <message>
        <source>Pick Rate = games the general appeared in ÷ all games of this mode.</source>
        <translation>出场率 = 该武将出场过的场次 ÷ 该模式总局数。</translation>
    </message>
    <message>
        <source>%1 — games: games this general appeared as %1 (each seat counts once).</source>
        <translation>%1 — 场次：该武将以此身份出场的对局数（每个座位计一次）。</translation>
    </message>
    <message>
        <source>%1 — wins: games this general won as %1.</source>
        <translation>%1 — 胜场：该武将以此身份出场且获胜的对局数。</translation>
    </message>
    <message>
        <source>%1 — win rate: wins ÷ games as %1; a general that appeared but never won shows 0%, one that never appeared stays blank.</source>
        <translation>%1 — 胜率：以此身份出场的胜场 ÷ 场次；出场过但从未获胜显示 0%，未出场留空。</translation>
    </message>
    <message>
        <source>%1 — role tendency: games as %1 ÷ the general's total games.</source>
        <translation>%1 — 身份倾向：以此身份出场的场次 ÷ 该武将总场次。</translation>
    </message>
    <message>
        <source>Total games of this general across all roles.</source>
        <translation>该武将全部身份合计的总场次。</translation>
    </message>
    <message>
        <source>Total wins of this general across all roles.</source>
        <translation>该武将全部身份合计的总胜场。</translation>
    </message>
    <message>
        <source>Total wins ÷ total games.</source>
        <translation>总胜场 ÷ 总场次。</translation>
    </message>
    <message>
        <source>Click a column header to sort; hover a column for what it counts.</source>
        <translation>点击列标题排序；悬停可查看该列的统计口径。</translation>
    </message>
    <message>
        <source>Games with Camp</source>
        <translation>出场局数</translation>
    </message>
    <message>
        <source>Win Rate when Fielded</source>
        <translation>出场胜率</translation>
    </message>
    <message>
        <source>Share of All Games</source>
        <translation>胜场占全部对局</translation>
    </message>
    <message>
        <source>Decisive games in which this camp had at least one seat. The Total row sums the camp appearances.</source>
        <translation>该阵营有座位出场的已分胜负对局数；总计行是各阵营出场局数之和。</translation>
    </message>
    <message>
        <source>Wins ÷ games with this camp: the share of games this camp won when it appeared.</source>
        <translation>胜场 ÷ 该阵营出场局数：该阵营出场时赢下的比例。</translation>
    </message>
    <message>
        <source>Wins ÷ all decisive games of the mode: this camp's wins as a share of every counted game.</source>
        <translation>胜场 ÷ 本模式全部计分的已分胜负对局数：该阵营胜场占所有对局的比例。</translation>
    </message>
    <message>
        <source>%1 Win Rate when Fielded</source>
        <translation>%1出场胜率</translation>
    </message>
    <message>
        <source>%1 Share of All Games</source>
        <translation>%1胜场占全部对局</translation>
    </message>
    <message>
        <source>Wins ÷ games of this version in which the camp appeared.</source>
        <translation>胜场 ÷ 该版本中该阵营出场的对局数。</translation>
    </message>
    <message>
        <source>Wins ÷ all decisive games of this version.</source>
        <translation>胜场 ÷ 该版本全部计分的已分胜负对局数。</translation>
    </message>
    <message>
        <source>No.</source>
        <translation>序号</translation>
    </message>
    <message>
        <source>Row number in the table as currently shown; it updates when rows are searched, filtered or sorted.</source>
        <translation>当前显示表格中的行号；搜索、筛选或排序后会随行位置更新。</translation>
    </message>
    <message>
        <source>Locate</source>
        <translation>定位</translation>
    </message>
    <message>
        <source>Locate the matching row in the full table; left click for the next match, right click for the previous one.</source>
        <translation>在全表中定位匹配的行；左键查找下一个，右键查找上一个。</translation>
    </message>
    <message>
        <source>No matching row found.</source>
        <translation>未找到匹配的行。</translation>
    </message>
</context>
<context>
    <name>AITestDeckTopDialog</name>
    <message>
        <source>Draw pile top</source>
        <translation>牌堆顶</translation>
    </message>
    <message>
        <source>The first row is the top card of the draw pile; the rest are drawn in order. Cards not listed keep their random order.</source>
        <translation>第一行是牌堆顶第一张，其余按顺序依次摸到；未列出的牌保持原本的随机顺序。</translation>
    </message>
    <message>
        <source>Card name</source>
        <translation>牌名</translation>
    </message>
    <message>
        <source>Suit and rank</source>
        <translation>花色点数</translation>
    </message>
    <message>
        <source>Add cards...</source>
        <translation>添加牌...</translation>
    </message>
    <message>
        <source>Remove selected</source>
        <translation>删除选中</translation>
    </message>
    <message>
        <source>Move up</source>
        <translation>上移</translation>
    </message>
    <message>
        <source>Move down</source>
        <translation>下移</translation>
    </message>
    <message>
        <source>Select draw pile top cards</source>
        <translation>选择牌堆顶的牌</translation>
    </message>
</context>
</TS>