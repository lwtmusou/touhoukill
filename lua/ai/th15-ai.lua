--纯狐
--[瑕秽]
function getChunhuaCard(player)
	local damage = "snatch|dismantlement|amazing_grace|archery_attack|savage_assault|iron_chain|collateral|fire_attack|drowning|await_exhausted|known_both|duel|lure_tiger"
	local recover = "slash|fire_slash|snatch|dismantlement|amazing_grace|archery_attack|savage_assault|iron_chain|collateral|fire_attack|drowning|await_exhausted|known_both|duel|lure_tiger"
	local damages = damage:split("|")
	local recovers = recover:split("|")

	for _,c in sgs.qlist(player:getCards("h")) do
		local name = c:objectName()
		if c:isBlack() and table.contains(damages, name) then
			return c
		elseif c:isRed() and table.contains(recovers, name) then
			return c
		end
	end
	return nil
end
sgs.ai_skill_invoke.xiahui = function(self, data)
	return true
end
sgs.ai_skill_playerchosen.xiahui = function(self,targets)
	if (targets:contains(self.player) and self.player:hasSkill("chunhua")) then
		local card = getChunhuaCard(self.player)
		if card then return self.player end
	end
	for _,p in sgs.qlist(targets) do
		if not self:isFriend(p) then return p end
	end
	return nil
end
-- 下回选人(展示/取牌): 对敌人为偏敌意, 对自己/友方为偏友好
sgs.ai_playerchosen_intention.xiahui = function(self, from, to)
	sgs.updateIntention(from, to, to == from and -20 or (self:isEnemy(to) and 30 or -20))
end
sgs.ai_skill_cardchosen.xiahui = function(self, who, flags)
	if self.player:objectName() == who:objectName() then
		local card = getChunhuaCard(self.player)
		if card then return card end
	end
end

--[纯化]
--[[
sgs.ai_skill_invoke.chunhua = function(self, data)
	local use = data:toCardUse()
	local e, f = 0, 0
	for _,p in sgs.qlist(use.to) do
		if use.card:isBlack() or (use.card:isRed() and p:isWounded()) then
			if self:isFriend(p) then
				f = f+1
			elseif self:isEnemy(p) then
				e = e+1
			end
		end
	end
	if use.card:isBlack() and e > f then return true end
	if use.card:isRed() and f > e then return true end
	return false
end
]]
sgs.ai_skill_choice.chunhua= function(self,  choices, data)
	local use = data:toCardUse()
	local e, f = 0, 0
	for _,p in sgs.qlist(use.to) do
		if choices:match("black") or (choices:match("red") and p:isWounded()) then
			if self:isFriend(p) then
				f = f+1
			elseif self:isEnemy(p) then
				e = e+1
			end
		end
	end
	if  e > f and choices:match("black") then return "black" end
	if f > e and choices:match("red") then return "red" end
	return "cancel"
end

--[杀意]
sgs.ai_skill_invoke.shayi = true
sgs.ai_skill_invoke.shayi_change = function(self, data)
	local lord = self.room:getLord()
	return self:isFriend(lord)
end

sgs.ai_skill_use["@@shayi"] = function(self, prompt)

	local ids=self.player:getTag("shayi"):toIntList()
	for _,id in sgs.qlist(ids) do
		local card = sgs.Sanguosha:getCard(id)
		local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
		self:useBasicCard(card, dummy_use)
		if dummy_use.card and not dummy_use.to:isEmpty() then
			local target_objectname = {}
			for _, p in sgs.qlist(dummy_use.to) do
				if self:isEnemy(p) then
					table.insert(target_objectname, p:objectName())
					return dummy_use.card:toString() .. "->" .. table.concat(target_objectname, "+")
				end
			end
		end
	end
	return "."
end

--赫卡提亚·拉碧斯拉祖利
sgs.shownCard_skill = "chunhua|santi"
--[三体]
sgs.ai_skill_invoke.santi =  true

--克劳恩皮丝
--[狂乱]
sgs.ai_skill_invoke.kuangluan1 = function(self, data)
	local target = data:toPlayer()

	if self:isEnemy(target) and  not self:hasSkills(sgs.shownCard_skill, target) then return true end
	if self:isFriend(target) and  self:hasSkills(sgs.shownCard_skill, target) then return true end
	return false
end
sgs.ai_skill_invoke.kuangluan2 = function(self, data)
	local target = data:toPlayer()
	if self:isEnemy(target) and  not target:hasSkill("jinguo") then return true end
	if self:isFriend(target) and  target:hasSkill("santi") then return true end
	return false
end
--[狱意]
sgs.ai_skill_cardask["@yuyi_discard"] = function(self, data)
	local damage = data:toDamage()
	if self:isFriend(damage.from) or not self.player:canDiscard(damage.from, "hs")
		or not self.player:canDiscard(self.player, "hs")    then
		return "."
	end

	local red, black = false, false
	for _,c in sgs.qlist(damage.from:getCards("s")) do
	   if (c:isBlack()) then black = true end
	   if (c:isRed()) then red = true end
	   if (black and red) then break end
	end
	local reds, blacks = {}, {}
	local cards = sgs.QList2Table(self.player:getCards("hs"))
	for _,c in ipairs(cards) do
	   if (c:isBlack()) then table.insert(blacks, c) end
	   if (c:isRed()) then table.insert(reds, c) end
	end

	local throw
	if red and #blacks > 0 then
		self:sortByUseValue(blacks, true)
		throw = blacks[1]
	elseif black and #reds > 0 then
		self:sortByUseValue(reds, true)
		throw = reds[1]
	else
		self:sortByUseValue(cards, true)
		throw = cards[1]
	end
	if throw:isRed() then
		self.player:setTag("yuyi_color",sgs.QVariant("red"))
	else
		self.player:setTag("yuyi_color",sgs.QVariant("black"))
	end
	return "$" .. throw:getId()
end

sgs.ai_skill_cardchosen.yuyi = function(self, who, flags)
	local color = self.player:getTag("yuyi_color"):toString()
	self.player:removeTag("yuyi_color")
	local reds, blacks = {}, {}
	for _,c in sgs.qlist(who:getCards("s")) do
	   if (c:isBlack()) then table.insert(blacks, c) end
	   if (c:isRed()) then table.insert(reds, c) end
	end
	if color == "red" and #blacks > 0 then
		self:sortByUseValue(blacks, true)
		return blacks[1]
	elseif color == "black" and #reds > 0 then
		self:sortByUseValue(reds, true)
		return reds[1]
	end

	local id = self:askForCardChosen(who, "hs", "dismantlement", sgs.Card_MethodDiscard)
	return sgs.Sanguosha:getCard(id)
end

--稀神探女
--[舌祸]
-- whether player holds a card of the category that can counter incoming_card
local shehuo_counter_target = function(self, player, incoming_is_ndtrick)
	local cards = sgs.QList2Table(player:getHandcards())
	for _, c in ipairs(cards) do
		if c:isKindOf("EquipCard") then return true end
		if incoming_is_ndtrick then
			-- only Slash-family basics can actually be used on the attacker
			if c:isKindOf("Slash") then return true end
		else
			if c:isKindOf("TrickCard") and not c:isKindOf("Nullification") then return true end
		end
	end
	return false
end
-- mode "basic": incoming card is a NDTrick; "trick": incoming card is a Slash
local shehuo_use_counter = function(self, target, mode)
	-- mode "basic": incoming card is a NDTrick -> counter with Slash family;
	-- mode "trick": incoming card is a Slash -> counter with non-Nullification trick
	-- when a trick is used to counter, prefer a Slash card as the counter (higher priority)
	local counter_trick = (mode == "trick")
	local counter_basic = (mode == "basic")
	local cards = self:getCards("sqchuangshi", "hs")
	local equip_cards = {}
	local slash_cards = {}
	for _, c in ipairs(cards) do
		if c:getTypeId() == sgs.Card_TypeBasic and c:isKindOf("Slash") then
			table.insert(slash_cards, c)
		end
		if c:getTypeId() == sgs.Card_TypeEquip then
			table.insert(equip_cards, c)
		end
	end
	local counter_order = cards
	if counter_trick then
		counter_order = {}
		for _, c in ipairs(slash_cards) do table.insert(counter_order, c) end
		for _, c in ipairs(cards) do
			if not (c:getTypeId() == sgs.Card_TypeBasic and c:isKindOf("Slash")) then table.insert(counter_order, c) end
		end
	end
	for _, c in ipairs(counter_order) do
		local dummy_use
		if counter_trick and c:getTypeId() == sgs.Card_TypeTrick and not c:isKindOf("Nullification") then
			dummy_use = { isDummy = true, to = sgs.SPlayerList() }
			self:useTrickCard(c, dummy_use)
		elseif counter_basic and c:getTypeId() == sgs.Card_TypeBasic and c:isKindOf("Slash") then
			dummy_use = { isDummy = true, to = sgs.SPlayerList() }
			self:useBasicCard(c, dummy_use)
		elseif counter_trick and c:getTypeId() == sgs.Card_TypeBasic and c:isKindOf("Slash") then
			dummy_use = { isDummy = true, to = sgs.SPlayerList() }
			self:useBasicCard(c, dummy_use)
		end
		if dummy_use and dummy_use.card and dummy_use.to and not dummy_use.to:isEmpty() then
			local names = {}
			local targeted = false
			for _, p in sgs.qlist(dummy_use.to) do
				table.insert(names, p:objectName())
				if p == target then targeted = true end
			end
			if targeted then
				return dummy_use.card:toString() .. "->" .. table.concat(names, "+")
			end
		end
	end
	-- fallback: using an equip card is also a different category and cancels the target
	for _, c in ipairs(equip_cards) do
		local dummy_use = { isDummy = true }
		self:useEquipCard(c, dummy_use)
		if dummy_use.card then
			return dummy_use.card:toString()
		end
	end
	return "."
end
sgs.ai_skill_invoke.shehuo = function(self, data)
	local parts = data:toString():split(":")
	if parts[1] ~= "target" then return false end
	local from = self.room:findPlayer(parts[2])
	local to = self.room:findPlayer(parts[3])
	if not from or not to then return false end
	local incoming = sgs.cloneCard(parts[4], sgs.Card_NoSuit, 0)
	if not incoming then return false end
	local ndtrick = incoming:isNDTrick()
	if self.player == from then
		-- attacker(探女自己出牌): 目标能反打 -> 不发动(送人头); 不能反打 -> 发动(变成不可响应的牌)
		local result = self:isEnemy(to) and not shehuo_counter_target(self, to, ndtrick)
		incoming:deleteLater()
		return result
	elseif self.player == to then
		-- 目标是探女. 她要二选一: (a) 用不同类别牌反打 -> 取消目标并反打对方; (b) 令此牌不可响应(杀必中/锦囊不可无懈).
		-- 收益比较只在"自己有牌可反打"时才有意义; 无牌反打只能吃(b), 那要看自己扛不扛得住.
		if not self:isEnemy(from) then
			incoming:deleteLater()
			return false
		end
		local canCounter = shehuo_counter_target(self, self.player, ndtrick)
		local worth = self:shehuoBenefit(incoming, from, self.player, canCounter)
		incoming:deleteLater()
		return worth
	end
	incoming:deleteLater()
	return false
end
sgs.ai_skill_use["BasicCard+^Jink,EquipCard|.|.|sqchuangshi"] = function(self, prompt, method)
	if string.sub(prompt, 1, #"@shehuo_use") == "@shehuo_use" then
		local target = self.player:getTag("shehuo_target"):toPlayer()
		if not target or not self:isEnemy(target) then return "." end
		return shehuo_use_counter(self, target, "basic")
	elseif string.sub(prompt, 1, #"@bengluo-use") == "@bengluo-use" then
		local cards =  self:getCards("sqchuangshi", "hs")
		self:sortByUseValue(cards)
		for _, card in ipairs(cards) do
			if card:getTypeId() == sgs.Card_TypeBasic and not card:isKindOf("Jink") then
				local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
				self:useBasicCard(card, dummy_use)
				if dummy_use.card then
					if dummy_use.to:isEmpty() then
						return dummy_use.card:toString()
					else
						local target_objectname = {}
						for _, p in sgs.qlist(dummy_use.to) do
							table.insert(target_objectname, p:objectName())
						end
						return dummy_use.card:toString() .. "->" .. table.concat(target_objectname, "+")
					end
				end
			elseif card:getTypeId() == sgs.Card_TypeEquip then
				local dummy_use = { isDummy = true }
				self:useEquipCard(card, dummy_use)
				if dummy_use.card then
					return dummy_use.card:toString()
				end
			end
		end
	end
	return "."
end
--反手使用锦囊 （弃疗、、、）
sgs.ai_skill_use["TrickCard+^Nullification,EquipCard|.|.|sqchuangshi"] = function(self, prompt, method)
	if string.sub(prompt, 1, #"@shehuo_use") == "@shehuo_use" then
		local target = self.player:getTag("shehuo_target"):toPlayer()
		if not target or not self:isEnemy(target) then return "." end
		return shehuo_use_counter(self, target, "trick")
	end
	return "."
end

--[shehuo] Benefit comparison: the two-way choice belongs to the target (Sagume herself),
-- i.e. she picks the better of "counter with a card of a different category" and
-- "make this card unrespondable". (cf. askForUseCard(player, ...) in th15.cpp)
--   A. counter: spend one card of a different category, cancel this target and play
--      that card at the opponent -> cancels the hit + hurts the opponent back
--   B. unrespondable: spend nothing, but must take this card (cannot Jink / Nullify)
-- Choose: counter first when possible; switch to B only when the counter card's
-- cost outweighs the gain.
function SmartAI:shehuoBenefit(incoming, from, to, canCounter)
	local isSlash = incoming:isKindOf("Slash")
	-- (B) gain of unrespondable: the value of this card landing / taking effect
	local gainB = isSlash and 1.0 or 0.8
	-- (A) gain of counter: cancel self as target (= avoid the hit) + land the counter card on the opponent
	local avoidLoss = isSlash and ((self:getCardsNum("Jink", to) > 0) and 0.5 or 1.2) or 0.8
	if to:getHp() <= 1 then avoidLoss = avoidLoss + 1.0 end
	local gainA = avoidLoss + 0.5
	-- cost of counter: is the different-category card worth giving up (estimate via cheapest)
	local costA = 0.6
	if not canCounter then costA = 99 end
	local netA = gainA - costA
	-- at 1 HP without a Jink, counter to block the hit; otherwise pick by net gain
	if to:getHp() <= 1 and isSlash then return true end
	return netA >= gainB
end

--[shehuo] External view: a single-target normal trick aimed at Sagume lets her counter
-- (play a different-category card back) and cancel the target - a wasted card for us.
-- So "use a normal trick on Sagume" is marked unprofitable.
-- Only trick_prohibit is added: Slash against Sagume is unaffected (explicit requirement).
-- Condition: not a friend + target is Sagume + the card is an NDTrick (not delayed/equip) + she has a counter card.
sgs.ai_trick_prohibit.shehuo = function(self, from, to, card)
	if not to or to:isDead() then return false end
	if not to:hasSkill("shehuo") then return false end
	if self:isFriend(from, to) then return false end
	if not card or not card:isNDTrick() then return false end
	return shehuo_counter_target(self, to, true)
end

--[慎言]
sgs.ai_skill_use["@@shenyan"] = function(self, prompt)
	local dummy_use = { isDummy = true, to = sgs.SPlayerList() }

	local card=sgs.cloneCard("await_exhausted", sgs.Card_NoSuit, 0)
	card:setSkillName("shenyan")
	card:deleteLater()

	self:useTrickCard(card, dummy_use)
	if not dummy_use.card then return false end
	if not dummy_use.to:isEmpty() then
		local target_objectname = {}

		for _, p in sgs.qlist(dummy_use.to) do
			--if (self:isEnemy(p) and not p:isChained())
			table.insert(target_objectname, p:objectName())
			if #target_objectname==2 then break end
		end
		if #target_objectname>0 then
			return dummy_use.card:toString() .. "->" .. table.concat(target_objectname, "+")
		end
	end
	return "."
end
sgs.ai_skill_invoke.shenyan = function(self, data)
	local current = self.room:getCurrent()
	return current and self:isFriend(current)
end

--哆来咪·苏伊特
--[捕梦]
sgs.ai_skill_invoke.bumeng = function(self, data)
	local from = data:toPlayer()
	--from = findPlayerByObjectName(self.room, move.from:objectName(), true)
	return from and self:isFriend(from)
end
sgs.ai_choicemade_filter.skillInvoke.bumeng = function(self, player, args)
	local move = player:getTag("bumeng"):toMoveOneTime()
	local from = nil
	if move.from then from = findPlayerByObjectName(self.room, move.from:objectName(), true) end
	if from and args[#args] == "yes" then
		sgs.updateIntention(player, from, -20)
	end
end
--[入梦]
sgs.ai_skill_invoke.rumeng = function(self, data)
	local current = self.room:getCurrent()
	return current and self:isEnemy(current)
end

sgs.ai_skill_playerchosen.chihou = function(self,targets)
	local targets_list = {}
	for _, t in sgs.qlist(targets) do
		if self:isEnemy(t) then table.insert(targets_list, t) end
	end

	if #targets_list == 0 then return targets:first() end
	self:sort(targets_list,"defense")
	return targets_list[1]
end
-- sgs.ai_playerchosen_intention.chihou = 10 -- TBD, concider Chunhua

local isChihouMagicAnalepticAvailable = function(self)
	local apple = self.player
	local other = apple:getTag("chihou_target"):toPlayer()
	if other and apple:getMark("ViewAsSkill_chihouEffect") > 0 and apple:getPhase() == sgs.Player_Play and not apple:hasUsed("chihouMagicAnaleptic") then
		local shownhandcards = {}
		for _, id in sgs.qlist(apple:getShownHandcards()) do table.insert(shownhandcards, id) end
		for _, id in sgs.qlist(other:getShownHandcards()) do table.insert(shownhandcards, id) end
		local flag
		for _, id in ipairs(shownhandcards) do
			local c = sgs.Sanguosha:getCard(id)
			if c:isBlack() then
				flag = true
				break
			end
		end
		if not flag then return end

		-- cut-down: do not judge pattern
		return true
	end
end

local isChihouAwaitExhaustedAvailable = function(self)
	local apple = self.player
	local other = apple:getTag("chihou_target"):toPlayer()
	if other and apple:getMark("ViewAsSkill_chihouEffect") > 0 and apple:getPhase() == sgs.Player_Play and not apple:hasUsed("chihouAwaitExhausted") then
		local shownhandcards = {}
		for _, id in sgs.qlist(apple:getShownHandcards()) do table.insert(shownhandcards, id) end
		for _, id in sgs.qlist(other:getShownHandcards()) do table.insert(shownhandcards, id) end
		local flag
		for _, id in ipairs(shownhandcards) do
			local c = sgs.Sanguosha:getCard(id)
			if c:isRed() then
				flag = true
				break
			end
		end
		if not flag then return end

		-- cut-down: do not judge pattern
		return true
	end
end

local chihouskill = {}
chihouskill.name = "chihou"
table.insert(sgs.ai_skills, chihouskill)
chihouskill.getTurnUseCard = function(self)
	if isChihouAwaitExhaustedAvailable(self) then
		return sgs.Card_Parse("await_exhausted:_chihou[no_suit:0]=.")
	end
	if isChihouMagicAnalepticAvailable(self) then
		local cards = sgs.QList2Table(self.player:getHandcards())
		self:sortByUseValue(cards)
		return sgs.Card_Parse("magic_analeptic:_chihou[to_be_decided:-1]=" .. cards[#cards]:getEffectiveId())
	end
end

sgs.ai_cardsview_valuable.chihou = function(self,class_name,player)
	if class_name == "Analeptic" and isChihouMagicAnalepticAvailable(self) then
		local cards = sgs.QList2Table(self.player:getHandcards())
		self:sortByUseValue(cards)
		return "magic_analeptic:_chihou[to_be_decided:-1]=" .. cards[#cards]:getEffectiveId()
	end
end

--清兰
--[异弹]
--[==[
local yidan_skill = {}
yidan_skill.name = "yidan"
table.insert(sgs.ai_skills, yidan_skill)
yidan_skill.getTurnUseCard = function(self, inclusive)
	--青兰ai写起来相当弃疗
	if (self.player:hasUsed("YidanCard")) then return nil end

	local cards = self.player:getCards("hs")
	cards=self:touhouAppendExpandPileToList(self.player,cards)
	if cards:isEmpty() then return nil end
	local avail = sgs.QList2Table(cards)

	self:sortByUseValue(avail)
	if #avail == 0 then return nil end

	return sgs.Card_Parse("@YidanCard="..avail[1]:getEffectiveId())

end
sgs.ai_skill_use_func.YidanCard=function(card,use,self)
	local target
	local card_name = "light_slash"

	local slash = sgs.cloneCard(card_name, sgs.Card_SuitToBeDecided, -1)
	slash:addSubcard(card)
	for _,p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if self:isEnemy(p) and not p:isKongcheng() and p:getShownHandcards():isEmpty() then
			if  not self.player:isProhibited(p, slash) then
				target = p
				break
			end
		end
	end
	if target then
		use.card = card
		if use.to then
			use.to:append(target)
			if use.to:length() >= 1 then return end
		end
	end
end

sgs.ai_use_priority.YidanCard = sgs.ai_use_priority.ThunderSlash + 0.2
--sgs.dynamic_value.damage_card.YidanCard = true

--[血杵] 默认触发
]==]
