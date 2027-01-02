-- 虹龙洞（th18）AI

-- ===== 天弓千亦 =====
--[司贸] 出牌阶段限一次，令二至四名有牌的角色各弃置一张牌，然后以其中一名为起点依次各获得这些弃置牌中一张
local simao_skill = {}
simao_skill.name = "simao"
table.insert(sgs.ai_skills, simao_skill)
simao_skill.getTurnUseCard = function(self)
	if self.player:hasUsed("SimaoCard") then return nil end
	local valid = 0
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if not p:isNude() then valid = valid + 1 end
	end
	if valid < 1 then return nil end
	return sgs.Card_Parse("@SimaoCard=.")
end
sgs.ai_use_value.SimaoCard = 3
sgs.ai_use_priority.SimaoCard = 3
sgs.ai_skill_use_func.SimaoCard = function(card, use, self)
	-- pick up to 4 non-nude targets: enemies first, then friends only if needed to reach 2
	local enemies, friends = {}, {}
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if not p:isNude() then
			if self:isEnemy(p) then table.insert(enemies, p)
			elseif self:isFriend(p) then table.insert(friends, p) end
		end
	end
	self:sort(enemies, "defense")
	local targets = {}
	local function add(p)
		if #targets < 4 then table.insert(targets, p) end
	end
	for _, p in ipairs(enemies) do add(p) end
	if #targets < 2 then
		for _, p in ipairs(friends) do add(p) end
	end
	if #targets < 2 then return end
	use.card = card
	if use.to then
		for _, p in ipairs(targets) do use.to:append(p) end
	end
end
-- 司贸: 选起点——让敌人先挑(拿好牌)不划算: 从自己的位置开始, 使敌人排在最后拿
sgs.ai_skill_playerchosen.simao = function(self, targets)
	-- start from the last target so the enemies (sorted first) get to pick later
	local list = sgs.QList2Table(targets)
	if #list == 0 then return nil end
	local friend
	for _, p in ipairs(list) do
		if self:isFriend(p) then friend = p break end
	end
	if friend then return friend end
	return list[#list]
end
-- 司贸选起点: 选友方/末位是为了让敌人后手拿牌, 对选定的人的意图按"偏友方"记录
sgs.ai_playerchosen_intention.simao = function(self, from, to)
	sgs.updateIntention(from, to, self:isFriend(to) and -30 or 10)
end
-- 被司贸要求弃牌: 给最便宜的牌
sgs.ai_skill_cardask["simao-discard1"] = function(self)
	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards == 0 then return "." end
	self:sortByKeepValue(cards)
	return "$" .. cards[1]:getEffectiveId()
end

--[流能] 可视为使用一张其他角色于当前回合内因使用/打出/弃置而失去的基本牌或普通锦囊牌，每回合限一次
sgs.ai_skill_invoke.liuneng = true

--[市荣] 主公技：其他龙势力角色出牌阶段限一次，可弃置一张牌令主公摸一张
-- 吕布: 作为龙势力角色使用 shirong_attach(视为使用 ShirongCard 给主公)
local shirong_attach_skill = {}
shirong_attach_skill.name = "shirong_attach"
table.insert(sgs.ai_skills, shirong_attach_skill)
shirong_attach_skill.getTurnUseCard = function(self)
	if self.player:isNude() then return nil end
	if self.player:getKingdom() ~= "hld" then return nil end
	-- at least one friend lord with shirong and not invoked and below hand limit
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if self:isFriend(p) and p:hasLordSkill("shirong") and not p:hasFlag("shirongInvoked")
			and p:getHandcardNum() < p:getMaxCards() then
			return sgs.Card_Parse("@ShirongCard=.")
		end
	end
	return nil
end
sgs.ai_use_value.ShirongCard = 2
sgs.ai_use_priority.ShirongCard = 1
sgs.ai_skill_use_func.ShirongCard = function(card, use, self)
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if self:isFriend(p) and p:hasLordSkill("shirong") and not p:hasFlag("shirongInvoked")
			and p:getHandcardNum() < p:getMaxCards() then
			use.card = card
			if use.to then use.to:append(p) end
			return
		end
	end
end
-- 出牌阶段开始(其他龙势力角色用市荣) 时如果被询问则允许
sgs.ai_skill_invoke.shirong_attach = true

-- ===== 饭纲丸龙 =====
--[涉政] 出牌阶段内使用牌时，可将牌堆底一张牌置入弃牌堆：同色则本牌和下一张不计次数；异色则弃一张牌
sgs.ai_skill_invoke.fgwlshezheng = function(self, data)
	-- 尽量发动: 同色白嫖次数, 异色要弃牌但可由 doDiscard 选便宜的
	return self.player:getHandcardNum() >= 2 or not self.player:isNude()
end
-- 涉政触发时若异色被迫弃牌: 用最便宜的
sgs.ai_skill_discard.fgwlshezheng = function(self, discard_num)
	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards == 0 then return {} end
	self:sortByKeepValue(cards)
	local out = {}
	for i = 1, math.min(discard_num, #cards) do out[#out + 1] = cards[i]:getId() end
	return out
end
--[觅机] 出牌阶段开始时/因弃置失去基本牌后，可观看牌堆底三张并获得其中一张当前回合未使用过的类别牌
sgs.ai_skill_invoke.miji = true
sgs.ai_skill_askforag.miji = function(self, card_ids)
	if #card_ids == 0 then return nil end
	local cards = {}
	for _, id in ipairs(card_ids) do
		local c = sgs.Sanguosha:getCard(id)
		if c then table.insert(cards, c) end
	end
	if #cards == 0 then return nil end
	-- card_ids are already filtered to "categories unused this turn"; pick the best one
	self:sortByUseValue(cards, true)
	return cards[1]:getEffectiveId()
end

-- ===== 姬虫百百世 =====
--[掘珠] 出牌阶段限一次，选择所有手牌数不小于你的其他角色，令其各选择：1.令你摸一张牌；2.摸一张牌，然后你可终止并视为对其使用【决斗】
local juezhu_skill = {}
juezhu_skill.name = "juezhu"
table.insert(sgs.ai_skills, juezhu_skill)
juezhu_skill.getTurnUseCard = function(self)
	if self.player:hasUsed("JuezhuCard") then return nil end
	local n = 0
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if p:getHandcardNum() >= self.player:getHandcardNum() then n = n + 1 end
	end
	if n == 0 then return nil end
	return sgs.Card_Parse("@JuezhuCard=.")
end
sgs.ai_use_value.JuezhuCard = 2.5
sgs.ai_use_priority.JuezhuCard = 2.5
sgs.ai_skill_use_func.JuezhuCard = function(card, use, self)
	-- 只在有人会被选中时用(能摸牌或能决斗); 否则空放无意义
	local n = 0
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if p:getHandcardNum() >= self.player:getHandcardNum() then n = n + 1 end
	end
	if n == 0 then return end
	use.card = card
end
-- 被掘珠点到的角色二选一: letdraw=(许褚方摸1) / draw=(自己摸1, 之后可能被决斗)
sgs.ai_skill_choice.juezhu = function(self, choices, data)
	if choices:match("draw") and choices:match("letdraw") then
		local from
		if type(data) == "userdata" then
			local ok, cu = pcall(function() return data:toCardUse() end)
			if ok and cu then from = cu.from end
		end
		if from and self:isEnemy(from) then
			-- 敌人用的掘珠: 我们不给他摸, 自己摸(draw)
			return "draw"
		end
		-- 友方用的掘珠: 让他摸(letdraw), 除非我们急需补牌
		if self:isWeak(self.player) then return "draw" end
		return "letdraw"
	end
	return choices:split("+")[1]
end
-- 掘珠: 是否对被抽到"draw"的敌人使用决斗(提示 d:<obj>)
sgs.ai_skill_invoke.juezhu = function(self, data)
	-- 询问时 data 是对手(被询问的玩家); 本函数是"我(许褚方)是否对其使用决斗"
	local target
	if type(data) == "userdata" then
		local ok, p = pcall(function() return data:toPlayer() end)
		if ok then target = p end
	end
	if not target then return false end
	if not self:isEnemy(target) then return false end
	if self.player:hasSkill("zhanyi") then return true end
	return self:getCardsNum("Slash") > getCardsNum("Slash", target, self.player)
end

--[zhanyi] Use X cards (X = HP - hand count, at least 1) as a Slash.
-- Rule: X = max(1, |HP - handcount|); in the play phase only when Slash::IsAvailable
-- holds (can still Slash this turn); as a response (SavageAssault / Duel / etc. asking
-- for a Slash) it can also be played as a Slash.
-- Cost: X handcards for the effect of 1 Slash. X=1 is near free; the larger X the worse.
-- Policy: use actively when X=1; never when X>2, except at low HP when asked to respond.
local zhanyi_skill = {}
zhanyi_skill.name = "zhanyi"
table.insert(sgs.ai_skills, zhanyi_skill)
local function zhanyi_num(player)
	return math.max(1, math.abs(player:getHp() - player:getHandcardNum()))
end

-- allow X>2 only while responding to a Slash request (SavageAssault / Duel) and low HP
local function zhanyi_responding_slash()
	local pattern = sgs.Sanguosha:getCurrentCardUsePattern()
	return pattern ~= nil and pattern:find("slash") ~= nil
end
-- low HP: down to 1 HP (near the dying line); follow the dying threshold when it changes
local function zhanyi_emergency(player)
	return player:getHp() <= player:dyingThreshold() and player:getHp() <= 1
end
-- a Peach / Analeptic on hand can save us -> do not burn X>2 zhanyi, keep the cards
local function zhanyi_has_rescue(player)
	local rescue = sgs.QList2Table(player:getCards("he"))
	for _, c in ipairs(rescue) do
		if c:isKindOf("Peach") or c:isKindOf("Analeptic") then return true end
	end
	return false
end

sgs.ai_view_as.zhanyi = function(card, player, card_place, class_name)
	-- handle Slash requests only
	if class_name and class_name ~= "Slash" then return nil end
	if not class_name then
		local pattern = sgs.Sanguosha:getCurrentCardUsePattern()
		if not pattern or not pattern:find("slash") then return nil end
	end
	if card_place == sgs.Player_PlaceSpecial or card:hasFlag("using") then return nil end
	local x = zhanyi_num(player)
	-- no Slash window in the play phase -> do not offer
	local reason = sgs.Sanguosha:getCurrentCardUseReason()
	if reason == sgs.CardUseStruct_CARD_USE_REASON_PLAY and not sgs.Slash_IsAvailable(player) then return nil end
	-- normally X<=2 only; X>=3 only at 1 HP, asked for a Slash, with no Peach/Analeptic
	if x > 2 and not (zhanyi_responding_slash() and zhanyi_emergency(player) and not zhanyi_has_rescue(player)) then return nil end
	return ("slash:zhanyi[%s:%s]=%d"):format(card:getSuitString(), card:getNumberString(), card:getEffectiveId())
end

zhanyi_skill.getTurnUseCard = function(self, inclusive)
	local player = self.player
	local x = zhanyi_num(player)
	-- play phase: never use X>2 proactively; at low HP it is still only a survival tool
	if x > 2 then return nil end
	if not sgs.Slash_IsAvailable(player) then return nil end
	local cards = sgs.QList2Table(player:getCards("hs"))
	if #cards < x then return nil end
	self:sortByKeepValue(cards)
	local ids = {}
	for i = 1, x do ids[#ids + 1] = cards[i]:getEffectiveId() end
	local card_str = ("slash:zhanyi[to_be_decided:0]=%s"):format(table.concat(ids, "+"))
	-- only fold when there is an enemy the Slash can actually reach and hurt
	local probe = sgs.Card_Parse(card_str)
	local usable = false
	for _, enemy in ipairs(self.enemies) do
		if player:canSlash(enemy) and self:slashIsEffective(probe, enemy) then usable = true break end
	end
	if not usable then return nil end
	return probe
end

-- ===== 菅牧典 =====
--[挑唆] 其他角色出牌阶段开始时，可将一张黑色牌交给其并横置或重置其与另一名角色；其此阶段用杀次数+1无距离，且杀/决斗不能选与它横竖状态不同的角色
sgs.ai_skill_invoke.tiaosuo = true
-- 挑唆选牌: 给受挑唆者的黑色牌优先便宜的(给盟友)/差的
sgs.ai_skill_use["@@tiaosuo"] = function(self, prompt)
	-- prompt: tiaosuo-ts:<target>; pick a black card + a second chained target
	local parsed = prompt:split(":")
	local target
	for _, p in sgs.qlist(self.room:getAlivePlayers()) do
		if p:objectName() == parsed[2] or p:getGeneralName() == parsed[2] then target = p break end
	end
	if not target then return "." end
	local cards = {}
	for _, c in sgs.qlist(self.player:getCards("hes")) do
		if c:isBlack() then table.insert(cards, c) end
	end
	if #cards == 0 then return "." end
	self:sortByKeepValue(cards)
	local chosen = cards[1]
	-- choose the second chained target: friend of the tiaosuo user or an enemy to chain
	local second
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if p ~= target and p:isAlive() then
			if self:isEnemy(p) then second = p break end
		end
	end
	if not second then
		for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
			if p ~= target and p:isAlive() then second = p break end
		end
	end
	if not second then return "." end
	return chosen:toString() .. "->" .. target:objectName() .. "+" .. second:objectName()
end
--[钻营] 结束阶段开始时，令一名处于连环状态的其他角色摸一张牌，然后若其手牌大于上限，你回复1或获得其两张牌
sgs.ai_skill_playerchosen.zuanying = function(self, targets)
	local list = sgs.QList2Table(targets)
	if #list == 0 then return nil end
	-- prefer enemy with >= maxcards+1 hand so we can rob 2
	self:sort(list, "handcard")
	for i = #list, 1, -1 do
		local p = list[i]
		if self:isEnemy(p) and p:getHandcardNum() >= p:getMaxCards() then
			return p
		end
	end
	for _, p in ipairs(list) do
		if self:isFriend(p) then return p end
	end
	return list[#list]
end
-- 钻营选目标: 对敌人选其是为了让其摸牌后抢劫(偏敌意), 对友方则偏友好
sgs.ai_playerchosen_intention.zuanying = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 40 or -30)
end
sgs.ai_skill_choice.zuanying = function(self, choices, data)
	local target = data:toPlayer()
	if choices:match("heal") and (self:isWeak(self.player) or not choices:match("rob")) then return "heal" end
	if choices:match("rob") then return "rob" end
	return choices:split("+")[1]
end
-- 钻营获得其两张牌: 选最贵的
sgs.ai_skill_cardchosen.zuanying = function(self, who, flags)
	local cards = sgs.QList2Table(who:getCards(flags))
	if #cards == 0 then return nil end
	self:sortByKeepValue(cards, true)
	return cards[1]
end

-- ===== 驹草山如 =====
--[博戏] 出牌阶段限一次，顺/逆时针令所有有牌角色各展示一张牌，然后可再展示一张；均展示后弃掉唯一最多的花色的牌，最少(可并列)花色各摸一张，最后可使用或获得其中一张
local boxi_skill = {}
boxi_skill.name = "boxi"
table.insert(sgs.ai_skills, boxi_skill)
boxi_skill.getTurnUseCard = function(self)
	if self.player:hasUsed("BoxiCard") then return nil end
	-- needs at least 2 players with cards
	local n = 0
	for _, p in sgs.qlist(self.room:getAlivePlayers()) do
		if not p:isNude() then n = n + 1 end
	end
	if n < 2 then return nil end
	return sgs.Card_Parse("@BoxiCard=.")
end
sgs.ai_use_value.BoxiCard = 2.5
sgs.ai_use_priority.BoxiCard = 2.5
sgs.ai_skill_use_func.BoxiCard = function(card, use, self)
	-- getNextAlive returns a const Player*, which SPlayerList:append rejects; findPlayer maps it back to ServerPlayer*
	local nextp = self.room:findPlayer(self.player:getNextAlive(1, false):objectName())
	local lastp = self.room:findPlayer(self.player:getLastAlive(1, false):objectName())
	-- pick the direction that puts more enemies later (so they pick last)
	local function count(a, b) return a and b and 1 or 0 end
	local cw_enemy, ccw_enemy = 0, 0
	for _, p in sgs.qlist(self.room:getAlivePlayers()) do
		if p ~= self.player and self:isEnemy(p) then
			if nextp == p then cw_enemy = cw_enemy + 1 end
			if lastp == p then ccw_enemy = ccw_enemy + 1 end
		end
	end
	local target = nextp
	if ccw_enemy > cw_enemy then target = lastp end
	if not target then return end
	use.card = card
	if use.to then use.to:append(target) end
end
-- 博戏展示牌(askForExchange reason="boxi", prompt="boxi-show:.."/"boxi-show-self"): 给最便宜的牌
sgs.ai_skill_discard.boxi = function(self, discard_num, min_num, optional, include_equip)
	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards == 0 then return {} end
	self:sortByKeepValue(cards)
	local out = {}
	for i = 1, math.min(discard_num, #cards) do out[#out + 1] = cards[i]:getId() end
	return out
end
-- 博戏最后 can use or obtain one of the discarded cards
sgs.ai_skill_use["@@boxi!"] = function(self, prompt)
	-- 若能使用则使用其中的牌, 否则获得最贵的
	local prop = self.player:property("boxi"):toString()
	local ids = string.split(prop, "+")
	local cards = {}
	for _, id in ipairs(ids) do
		local idn = tonumber(id)
		if idn then
			local c = sgs.Sanguosha:getCard(idn)
			if c then table.insert(cards, c) end
		end
	end
	if #cards == 0 then return "." end
	-- try to use a card (e.g. beneficial or damaging)
	for _, c in ipairs(cards) do
		local dummy = { isDummy = true, to = sgs.SPlayerList() }
		self:useCardByClassName(c, dummy)
		if dummy.card then
			local names = {}
			if dummy.to then
				for _, p in sgs.qlist(dummy.to) do table.insert(names, p:objectName()) end
			end
			if #names > 0 then
				return dummy.card:toString() .. "->" .. table.concat(names, "+")
			end
			return dummy.card:toString()
		end
	end
	-- otherwise obtain the most valuable
	self:sortByUseValue(cards, true)
	return cards[1]:toString()
end

-- ===== 山城高岭 =====
--[营计] 一名角色出牌阶段结束时，若其最后使用的牌是普通锦囊且在弃牌堆，可将之置于"货"；一名角色出牌阶段使用第一张牌为基本牌且你有"货"，可获得之，然后其获得一张"货"
sgs.ai_skill_invoke.yingji = true
-- 被营计拿走"货"时不想给: 选"yingji-get"的 @yingji! 由 AI 处理
sgs.ai_skill_use["@@yingji!"] = function(self, prompt)
	-- 给一张"货": 选最便宜的(自己用不上)
	local ids = sgs.QList2Table(self.player:getPile("goods"))
	if #ids == 0 then return "." end
	local cards = {}
	for _, id in ipairs(ids) do
		local c = sgs.Sanguosha:getCard(id)
		if c then table.insert(cards, c) end
	end
	if #cards == 0 then return "." end
	self:sortByUseValue(cards, true)
	return cards[1]:toString()
end
--[滞销] 锁定技: 摸牌阶段开始时若"货"多于体力上限，放弃摸牌并获得所有"货"
-- 无需 AI

-- ===== 玉造魅须丸 =====
--[铸玉] 摸牌阶段结束时，展示牌堆底三张，可弃一张牌并按花色选择使用同花色牌或弃掉不同花色牌，剩余同花色可当杀或交给一名角色
sgs.ai_skill_invoke.zhuyu = true
-- 铸玉弃牌(zhuyu-discard1): 给最便宜的牌, 尽量选能与牌堆底牌花色匹配的牌来使用
sgs.ai_skill_cardask["zhuyu-discard1"] = function(self)
	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards == 0 then return "." end
	-- the three pile cards are in player property "zhuyu"
	local prop = self.player:property("zhuyu"):toString()
	local ids = string.split(prop, "+")
	local suit_count = {}
	for _, id in ipairs(ids) do
		local c = sgs.Sanguosha:getCard(tonumber(id))
		if c then suit_count[c:getSuitString()] = (suit_count[c:getSuitString()] or 0) + 1 end
	end
	self:sortByKeepValue(cards)
	for _, c in ipairs(cards) do
		if (suit_count[c:getSuitString()] or 0) >= 1 then return "$" .. c:getEffectiveId() end
	end
	return "$" .. cards[1]:getEffectiveId()
end
sgs.ai_skill_use["@@zhuyu-card1!"] = function(self, prompt)
	-- 使用同花色的牌: 选最有价值的可用的牌
	local prop = self.player:property("zhuyu"):toString()
	local ids = string.split(prop, "+")
	local used = string.split(self.player:property("zhuyuUsed"):toString(), "+")
	local candidates = {}
	for _, id in ipairs(ids) do
		local idn = tonumber(id)
		local c = sgs.Sanguosha:getCard(idn)
		if c and not table.contains(used, id) then
			table.insert(candidates, c)
		end
	end
	self:sortByUseValue(candidates)
	for _, c in ipairs(candidates) do
		local dummy = { isDummy = true, to = sgs.SPlayerList() }
		self:useCardByClassName(c, dummy)
		if dummy.card then
			-- 必须返回 ZhuyuUseDiscardPileCard 虚拟卡(不是原卡): 原卡直接走 onUse
			-- 不经过 validate, zhuyuUsed 不会累积 -> C++ forever 循环会反复问同一张
			-- (曾导致「无中生有」被无限使用 + 每次摸2张)。
			local vc = sgs.Card_Parse("@ZhuyuUseDiscardPileCard=" .. c:getId())
			local card_str = vc and vc:toString() or dummy.card:toString()
			local names = {}
			if dummy.to then
				for _, p in sgs.qlist(dummy.to) do table.insert(names, p:objectName()) end
			end
			if #names > 0 then return card_str .. "->" .. table.concat(names, "+") end
			return card_str
		end
	end
	return "."
end
sgs.ai_skill_use["@@zhuyu-card2!"] = function(self, prompt)
	-- 同理
	return sgs.ai_skill_use["@@zhuyu-card1!"](self, prompt)
end
sgs.ai_skill_use["@@zhuyu-card3!"] = function(self, prompt)
	-- 剩余的牌同花色: 当杀使用或交出——优先当杀打敌人
	local prop = self.player:property("zhuyu"):toString()
	local ids = string.split(prop, "+")
	local used = string.split(self.player:property("zhuyuUsed"):toString(), "+")
	local cards = {}
	for _, id in ipairs(ids) do
		if not table.contains(used, id) then
			local c = sgs.Sanguosha:getCard(tonumber(id))
			if c then table.insert(cards, c) end
		end
	end
	if #cards == 0 then return "." end
	local sub = {}
	for _, c in ipairs(cards) do sub[#sub + 1] = c:getId() end
	local s = sgs.cloneCard("Slash", sgs.Card_SuitToBeDecided, -1)
	s:setSkillName("_zhuyu")
	for _, id in ipairs(sub) do s:addSubcard(id) end
	local use = { isDummy = true, to = sgs.SPlayerList() }
	self:useCardSlash(s, use)
	if use.card and use.to and not use.to:isEmpty() then
		local names = {}
		for _, p in sgs.qlist(use.to) do table.insert(names, p:objectName()) end
		-- 必须返回 ZhuyuSlashCard 虚拟卡（不是元卡 Slash）才能走 ZhuyuSlashCard::validate
		local vc = sgs.Card_Parse("@ZhuyuSlashCard=" .. table.concat(sub, "+"))
		local card_str = vc and vc:toString() or s:toString()
		local ret = card_str .. "->" .. table.concat(names, "+")
		s:deleteLater()
		return ret
	end
	s:deleteLater()
	-- 交出: 给友方
	local target
	for _, p in ipairs(self.friends_noself) do target = p break end
	if target then
		local vc = sgs.Card_Parse("@ZhuyuSlashCard=" .. table.concat(sub, "+"))
		local card_str = vc and vc:toString() or ""
		if card_str ~= "" then
			return card_str .. "->" .. target:objectName()
		end
	end
	return "."
end
--[戍珠] 其他角色弃牌阶段开始时，若其手牌数大于上限，可展示其一张手牌并置入牌堆底或弃置
sgs.ai_skill_invoke.shuzhu = function(self, data)
	local target = data:toPlayer()
	if not target then return false end
	return self:isEnemy(target) or self:isFriend(target)
end
sgs.ai_skill_choice.shuzhu = function(self, choices, data)
	-- put(牌堆底) 或 discard(弃置)
	local target = data:toPlayer()
	if choices:match("discard") and self:isEnemy(target) then return "discard" end
	if choices:match("put") then return "put" end
	return choices:split("+")[1]
end

-- ===== 豪德寺三花 =====
--[次招] only invoke for an ally; with 2+ hand cards always invoke, with our last hand card only
-- invoke when that ally cannot reach any enemy
local cizhao_can_reach_enemy = function(self, target)
	for _, p in sgs.qlist(self.room:getAlivePlayers()) do
		if p ~= target and self:isEnemy(p) then
			if target:distanceTo(p) <= target:getAttackRange() then return true end
		end
	end
	return false
end
sgs.ai_skill_invoke.cizhao = function(self, data)
	local target = data and data:toPlayer()
	if not target then return false end
	if not self:isFriend(target) then return false end
	if self.player:getHandcardNum() <= 1 then
		return not cizhao_can_reach_enemy(self, target)
	end
	return true
end
-- target picks discard(distance -1) over draw(distance +2); invoked only after ai_skill_choice chose discard
sgs.ai_skill_discard.cizhao2 = function(self, discard_num)
	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards == 0 then return {} end
	self:sortByKeepValue(cards)
	local out = {}
	for i = 1, math.min(discard_num, #cards) do out[#out + 1] = cards[i]:getId() end
	return out
end
-- give one card (askForExchange reason="cizhao1"): pick the low-value card that leaves our remaining hand in one color
sgs.ai_skill_discard.cizhao1 = function(self, discard_num)
	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards == 0 then return {} end
	self:sortByKeepValue(cards)
	if #cards == 1 then return { cards[1]:getId() } end
	for _, c in ipairs(cards) do
		local seen, color = false, nil
		local ok = true
		for _, other in ipairs(cards) do
			if other:getId() ~= c:getId() then
				local col = other:isRed()
				if color == nil then color = col
				elseif color ~= col then ok = false break end
				seen = true
			end
		end
		if seen and ok then return { c:getId() } end
	end
	return { cards[1]:getId() }
end
-- 次招接受方(被给牌的角色)的选择: 1) draw=摸1, 本回合与他人距离+2; 2) discard=弃1, 本回合与他人距离-1
sgs.ai_skill_choice.cizhao = function(self, choices, data)
	if choices:match("draw") and choices:match("discard") then
		-- 距离+2 让该角色离别人远(更安全但摸牌), -1 让其更近(更具威胁但弃牌)
		-- 该角色是被次招给牌的人: 友方希望其安全(选+2 摸牌), 敌方希望其离我们远(也选+2 摸牌)
		-- 但若其是敌方且处于危险(残血), 让其+2 距离反而是保护它, 所以敌方残血时选 -1(弃牌并离家近)
		local p = self.player
		if self:isEnemy(p) then
			if self:isWeak(p) and choices:match("discard") then return "discard" end
			if choices:match("draw") then return "draw" end
			return "discard"
		end
		if choices:match("draw") then return "draw" end
	end
	return "."
end
-- 次招弃牌(discard1): 给最便宜的牌
sgs.ai_skill_cardask["@cizhao-discard1"] = function(self)
	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards == 0 then return "." end
	self:sortByKeepValue(cards)
	return "$" .. cards[1]:getEffectiveId()
end
--[淡然] 若手牌颜色相同，可将所有手牌当【闪】使用或打出，结算后视为使用【无中生有】
sgs.ai_view_as.danran = function(card, player, card_place, class_name)
	if class_name and class_name ~= "Jink" then return nil end
	local hand_red, hand_black = 0, 0
	local target
	for _, c in sgs.qlist(player:getHandcards()) do
		if c:isRed() then hand_red = hand_red + 1
		elseif c:isBlack() then hand_black = hand_black + 1 end
	end
	if hand_red > 0 and hand_black > 0 then return nil end
	if hand_red == 0 and hand_black == 0 then return nil end
	if card_place ~= sgs.Player_PlaceHand then return nil end
	if card:hasFlag("using") then return nil end
	-- card must be one of the hand; all hand cards become Jink
	local ids = {}
	for _, c in sgs.qlist(player:getHandcards()) do ids[#ids + 1] = c:getEffectiveId() end
	return "jink:danran=" .. table.concat(ids, "+")
end

-- ===== 菅牧典 钻营 由前文已写 =====
-- 司贸/掘珠/博戏/铸玉 卡牌的意图(使用者对目标): 对敌人用为偏敌意, 对队友/自己用为偏友好
sgs.ai_card_intention.SimaoCard = function(self, card, from, tos)
	for _, to in ipairs(tos) do
		sgs.updateIntention(from, to, self:isEnemy(to) and 10 or -10)
	end
end
sgs.ai_card_intention.JuezhuCard = function(self, card, from, tos)
	for _, to in ipairs(tos) do
		sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -10)
	end
end
sgs.ai_card_intention.BoxiCard = function(self, card, from, tos)
	for _, to in ipairs(tos) do
		sgs.updateIntention(from, to, self:isEnemy(to) and 10 or -10)
	end
end
sgs.ai_card_intention.ZhuyuSlashCard = function(self, card, from, tos)
	for _, to in ipairs(tos) do
		sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -10)
	end
end
