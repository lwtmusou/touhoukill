--伊吹萃香
--[醉月]
--酒貌似是使用就根本就不过useBasicCard。。。。不能通过turnuse插入card列表。。。
--而是在使用杀的usecard function里调用的 getCardId。。。这个函数丝毫不用到getTurnUse。。。

sgs.ai_cardneed.zuiyue = function(to, card, self)
	return card:isKindOf("Slash")  or card:isKindOf("TrickCard")
end

--[斗酒]
function SmartAI:cautionDoujiu(player,card)
	player = player or self.player
	--if player:getPhase() ~=sgs.Player_Play then
	--	return false
	--end
	local  zhan006 = self.room:findPlayerBySkillName("doujiu")
	if not zhan006
	or not self:isEnemy(zhan006)
	or zhan006:isKongcheng() then

		return false
	end
	local enemy_card=self:getMaxCard(zhan006)
	local f_card=self:getMaxCard()
	local enemy_number=0
	local f_number=0
	if enemy_card then
		enemy_number=enemy_card:getNumber()
	end
	if f_card then
		f_number=f_card:getNumber()
	end
	if f_number<7 then
		if self:getOverflow(player)>0 then
			return self:touhouIsPriorUseOtherCard(player,card)
		else
			return true
		end
	else
		return enemy_number >f_number
	end
	return false
end
sgs.ai_skill_invoke.doujiu =function(self,data)
	local target= data:toPlayer()
	if self:isEnemy(target) then
		if not self.player:isKongcheng() then
			self.doujiu_card=  self:getMaxCard():getEffectiveId()
		end
		return true
	end
	return false
end
sgs.ai_choicemade_filter.skillInvoke.doujiu = function(self, player, args, data)
	local target =data:toPlayer()
	if target then
		if args[#args] == "yes" then
			sgs.updateIntention(player, target, 50)
		end
	end
end
function sgs.ai_skill_pindian.doujiu(minusecard, self, requester, maxcard)
	return self:getMaxCard()
end
sgs.ai_cardneed.doujiu = function(to, card, self)
	return card:getNumber() > 10
end

--[宴会]
local yanhuivs_skill = {}
yanhuivs_skill.name = "yanhui_attach"
table.insert(sgs.ai_skills, yanhuivs_skill)
function yanhuivs_skill.getTurnUseCard(self)
		if self.player:isKongcheng() then return nil end
		if self.player:getKingdom() ~="zhan" then return nil end
		local handcards = {}
		for _,c in sgs.qlist(self.player:getCards("hs")) do
			if c:isKindOf("Peach") or c:isKindOf("Analeptic") then
				table.insert(handcards, c)
			end
		end
		if #handcards  ==0 then return nil end
		self:sortByUseValue(handcards)

		return sgs.Card_Parse("@YanhuiCard=" .. handcards[1]:getEffectiveId())
end

sgs.ai_skill_use_func.YanhuiCard = function(card, use, self)
	local targets = {}
	for _,friend in ipairs(self.friends_noself) do
		if friend:hasLordSkill("yanhui") and friend:isWounded() then
			table.insert(targets, friend)
		end
	end
	if #targets > 0 then
		use.card = card
		if use.to then
			use.to:append(targets[1])
			return
		end
	end
end

--四季映姬·夜摩仙那度
--[审判]
sgs.ai_skill_playerchosen.shenpan = function(self, targets)
	--需要check damage prohibit
	local target_table = self:getEnemies(self.player)
	if #target_table==0 then return nil end
	self:sort(target_table, "hp")
	local shenpan_targets={}
	local weak_targets={}
	local chain_targets={}
	local good_friends={}
	local x,y
	for _,target in pairs(target_table) do
		if  self:damageIsEffective(target, sgs.DamageStruct_Thunder, self.player) then
			local damage=sgs.DamageStruct("shenpan", self.player, target, 1, sgs.DamageStruct_Thunder)

			local final_damage=self:touhouDamage(damage,self.player,target)
			if not (final_damage.damage <=0) then
				x,y=self:touhouChainDamage(damage,self.player,target)
				if x>y then
					table.insert(chain_targets,target)
				end
				if self:isWeak(target)  then
					table.insert(weak_targets,target)
				end
				final_hp= math.max(0,target:getHp()-final_damage.damage)
				if target:getHandcardNum()>final_hp  then
					table.insert(shenpan_targets,target)
				end
			end
		end
	end
	for _,p in pairs (self.friends_noself)do
		if p:hasSkill("jingdian") then
			table.insert(good_friends,p)
		end
	end
	need_shenpan=true
	if self:isWeak(self.player) and self.player:getHandcardNum()<3
	and not self:willSkipPlayPhase(self.player)
	and #weak_targets==0 then
		need_shenpan=false
	end
	if need_shenpan then
		if #weak_targets>0 then
			if #chain_targets>0 then
				for _,p in pairs(weak_targets) do
					if p:isChained() then return p end
				end
			else
				return weak_targets[1]
			end
		end
		if #chain_targets>0 then
			if #shenpan_targets>0 then
				for _,p in pairs(shenpan_targets) do
					if p:isChained() then return p end
				end
			else
				return chain_targets[1]
			end
		end
		if #shenpan_targets>0 then
			self:sort(shenpan_targets, "hp")
			return shenpan_targets[1]
		end
		if #good_friends>0 then
			return good_friends[1]
		end
	end
	return nil
end
sgs.ai_skill_invoke.shenpan =true
sgs.ai_playerchosen_intention.shenpan =function(self, from, to)
	local intention = 0
	if to:hasSkill("jingdian") then
		intention = -30
	end
	sgs.updateIntention(from, to, intention)
end

--[悔悟]
function huiwu_judge(self,owner,card, invoker)
	if card:isKindOf("AmazingGrace") then
		return 3
	end
	if card:isKindOf("GodSalvation") then
		if owner:isWounded() then
			return 2
		else
			return 1
		end
	end
	if card:isKindOf("IronChain") then
		if owner:isChained() then
			return 2
		else
			return 1
		end
	end
	if   card:isKindOf("Dismantlement") or card:isKindOf("Snatch") then
		-- todo: 不要在更新intention的时候用isfriend！
		if self:isFriend(owner, invoker) and owner:getCards("j"):length()>0 then
			return 2
		end
		if self:isEnemy(owner, invoker) and owner:getCards("j"):length()>0  and owner:isNude() then
			return 2
		end
		return 1
	end
	return 1
end
sgs.ai_skill_invoke.huiwu =function(self,data)
	local owner=self.player:getTag("huiwu_owner"):toPlayer()
	local card=data:toCardUse().card
	if not owner then return false end
	return self:isFriend(owner)
end
sgs.ai_choicemade_filter.skillInvoke.huiwu = function(self, player, args, data)
	local card=data:toCardUse().card
	local to=player:getTag("huiwu_owner"):toPlayer()
	res=huiwu_judge(self,to,card)

	if args[#args] == "yes" then
		sgs.updateIntention(player, to, -20)
	else
		sgs.updateIntention(player, to, 20)
	end
end
sgs.ai_benefitBySlashed.huiwu = function(self, card,source,target)
	return true
end
sgs.ai_skill_invoke.huiwu_nullify = function(self, data)
	local use = data:toCardUse()
	local card= use.card
	return huiwu_judge(self, self.player, card, use.from) == 1
end

--[花冢]
sgs.ai_skill_invoke.huazhong = function(self, data)
	if not self:invokeTouhouJudge() then return false end
	local to =data:toPlayer()
	return self:isFriend(to)
end
sgs.ai_choicemade_filter.skillInvoke.huazhong = function(self, player, args, data)
	local to=data:toPlayer()
	if to then
		if args[#args] == "yes" then
			sgs.updateIntention(player, to, -60)
		else
			local wizard_harm = false
			for _, aplayer in sgs.qlist(self.room:getAlivePlayers()) do
				if self:hasSkills(sgs.wizard_harm_skill , aplayer) then
					wizard_harm = true
				end
			end
			if not wizard_harm then
				sgs.updateIntention(player, to, 10)
			end
		end
	end
end

--小野塚小町
--[冥途]
sgs.ai_skill_invoke.mingtu = true
--[薄命]
sgs.ai_skill_invoke.boming =  true
sgs.ai_damageCaused.boming = function(self, damage)
	if damage.card and not damage.chain and not damage.transfer then
		if  damage.card:isKindOf("Slash") and  damage.to:getHp() <= damage.to:dyingThreshold() then
			damage.damage=damage.damage+2
		end
	end
	return damage
end
sgs.ai_cardneed.boming = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return getCardsNum("Slash", to, self.player) <1
		and card:isKindOf("Slash")
	end
end

--风见幽香
--[威压]
sgs.ai_skill_invoke.weiya =  function(self,data)
	--AOE情况下，更复杂的判断情况，放弃了
	local use =data:toCardUse()
	if use and use.from and self:isFriend(use.from) then return false end
	local resp = data:toCardResponse()
	if resp and resp.m_from and self:isFriend(resp.m_from) then return false end
	return true
end
function SmartAI:hasWeiya(player)
	player=player or self.player
	local current=self.room:getCurrent()
	if current and current:isAlive() and current:hasSkill("weiya") then
		if player:objectName()== current:objectName() then
			return false
		else
			return true
		end
	end
	return false
end

sgs.ai_skill_cardask["@weiya"] = function(self, data, pattern, target)
	local Pattern2ClassName = {
		["slash"] = "Slash", ["jink"] = "Jink",
		["peach"] = "Peach", ["analeptic"] = "Analeptic",
		["nullification"] = "Nullification"
	}
	if Pattern2ClassName[pattern] then
		local cards = self.player:getHandcards()
		for _, card in sgs.qlist(cards) do
			if card:isKindOf(Pattern2ClassName[pattern]) then
				return "$" .. card:getEffectiveId()
			end
		end
	end
	return "."
end

--[繁花]
local fanhua_suits = function(player)
	local suits = {}
	local add = function(p)
		for _, c in sgs.qlist(p:getEquips()) do suits[c:getSuitString()] = true end
		for _, c in sgs.qlist(p:getJudgingArea()) do suits[c:getSuitString()] = true end
	end
	for _, p in sgs.qlist(player:getAliveSiblings()) do add(p) end
	add(player)
	return suits
end
local fanhua_skill = {}
fanhua_skill.name = "fanhua"
table.insert(sgs.ai_skills, fanhua_skill)
function fanhua_skill.getTurnUseCard(self)
	if self.player:hasFlag("fanhua") then return nil end
	if not sgs.Slash_IsAvailable(self.player) then return nil end
	local suits = fanhua_suits(self.player)
	local pick = function(list)
		list = sgs.QList2Table(list)
		self:sortByUseValue(list, true)
		for _, c in ipairs(list) do
			if suits[c:getSuitString()] then return c end
		end
		return nil
	end
	local handcards = self.player:getHandcards()
	handcards = self:touhouAppendExpandPileToList(self.player, handcards)
	local chosen = pick(handcards)
	if not chosen then chosen = pick(self.player:getEquips()) end
	if not chosen then return nil end
	local suit = chosen:getSuitString()
	local number = chosen:getNumberString()
	local card_id = chosen:getEffectiveId()
	local skillcard = sgs.Card_Parse(("slash:fanhua[%s:%s]=%d"):format(suit, number, card_id))
	assert(skillcard)
	return skillcard
end
sgs.ai_view_as.fanhua = function(card, player, card_place, class_name)
	if class_name and class_name ~= "Slash" then return nil end
	if not class_name then
		local pattern = sgs.Sanguosha:getCurrentCardUsePattern()
		if not pattern or not pattern:find("slash") then return nil end
	end
	if player:hasFlag("fanhua") then return nil end
	if card_place == sgs.Player_PlaceSpecial or card:hasFlag("using") then return nil end
	local suits = fanhua_suits(player)
	if not suits[card:getSuitString()] then return nil end
	local suit = card:getSuitString()
	local number = card:getNumberString()
	local card_id = card:getEffectiveId()
	return ("slash:fanhua[%s:%s]=%d"):format(suit, number, card_id)
end

--梅蒂欣·梅兰可莉
--[剧毒]
sgs.ai_skill_invoke.judu =function(self,data)
	if not self:invokeTouhouJudge() then return false end
	local target=data:toPlayer()
	if self:isEnemy(target) then
		return true
	end
end
sgs.ai_choicemade_filter.skillInvoke.judu = function(self, player, args, data)
	local target = data:toPlayer()
	if args[#args] == "yes" then
		sgs.updateIntention(player, target, 70)
	end
end
sgs.ai_skillProperty.judu = function(self)
	return "cause_judge"
end

--[恨意]
sgs.ai_skill_invoke.henyi =function(self,data)
	local dummy_use = { isDummy = true, to = sgs.SPlayerList() }
	local card = sgs.cloneCard("archery_attack", sgs.Card_NoSuit, 0)
	card:setSkillName("henyi")
	card:deleteLater()
	self:useTrickCard(card, dummy_use)
	if  dummy_use.card then return true end
	return false
end

--文花帖SP文
--[偷拍]
function SmartAI:toupaiValue(player)
	if self:touhouHandCardsFix(player) then
		return 0
	end

	local value=0
	if player:hasSkills("xisan|yongheng|kongpiao") then
		value= - 20
	end
	for _, card in sgs.qlist(player:getHandcards()) do
		local flag = string.format("%s_%s_%s", "visible", global_room:getCurrent():objectName(), player:objectName())
		if  card:hasFlag("visible") or card:hasFlag(flag) then
			if card:isKindOf("BasicCard")  then
					value=value+10
				if card:isRed() and player:hasSkill("qucai") then
					value=value+20
				end
				if card:isKindOf("Peach") then
					value=value+10
				end
			end
		else
			value=value+5
		end
	end
	return value
end
sgs.ai_skill_use["@@toupai"] = function(self, prompt)
	self:sort(self.enemies,"handcard")
	self.enemies = sgs.reverse(self.enemies)
	local enemies = self.enemies
	for _,p in pairs(self.enemies) do
		if p:isKongcheng() or self:touhouHandCardsFix(p)  then
			table.removeOne(enemies, p)
		end
	end
	if #enemies==0 then return "." end
	enemy_table={}
	for _,e in pairs (enemies) do
		local array={player=e, value=self:toupaiValue(e)}
		table.insert(enemy_table,array)
	end
	local compare_func = function(a, b)
		return a.value > b.value
	end
	table.sort(enemy_table, compare_func)
	local target_objectname = {}
	for _, t in ipairs(enemy_table) do
		if t.value < 15 and #target_objectname == 0 then return "." end
		table.insert(target_objectname, t.player:objectName())
		if #target_objectname >=2 then break end
	end
	if #target_objectname >=0 then
		return "@ToupaiCard=.->" .. table.concat(target_objectname, "+")
	end
	return "."
end
sgs.ai_card_intention.ToupaiCard = 50
--[取材]
sgs.ai_skill_invoke.qucai = true

--比那名居天子
--[绯想]
-- [feixiang] Retrial target/card selection.
-- Decision is keyed on the value of the current judge card (judge.card):
--   low (< 7)  -> prefer enemy equipment (retrial works; also strips the enemy).
--   high (>= 7)-> prefer own cards, then friends' equipment.
-- If no retriable card exists:
--   low  -> hit enemy equipment first (even without a good result), else random enemy hand card.
--   high -> own hand -> friends' hand -> friendly lowest-value equipment.
-- If judge.card is a Peach: never pick an enemy as the retrial target; use own/friendly cards.
local feixiangLowJudgeThreshold = 7

-- A Peach must not be used as a retrial card at all (never hand it to the opponent,
-- and do not throw away our own Peach either).
local function feixiangFilterNonPeach(cards)
	local out = {}
	for _, c in ipairs(cards) do
		if not c:isKindOf("Peach") then table.insert(out, c) end
	end
	return out
end

local function feixiangIsEnemy(self, from, target)
	if from:objectName() == target:objectName() then return false end
	return self:isEnemy(from, target) == true
end

-- Same good/bad check as SmartAI:getRetrialCardId: does setting 'card' as the judge
-- card give a good result for the judge owner (inverted for enemies)?
local function feixiangRetrialGood(self, judge, card, is_self)
	local reason = judge.reason
	local who = judge.who
	local need_reverse = false
	if reason == "lightning" and who:hasSkill("jingdian") then
		need_reverse = true
	elseif reason == "pohuai" and self:isFriend(who) then
		local need_pohuai = false
		if self:pohuaiBenefit(who) > 0 then
			need_pohuai = true
		elseif who:hasSkill("yuxue") then
			local callback = sgs.ai_need_damaged["yuxue"]
			if callback and callback(self, who, who) then need_pohuai = true end
		end
		need_reverse = not need_pohuai
	end
	local good = judge:isGood(card)
	if need_reverse then good = not good end
	if self:isFriend(who) then return good end
	if self:isEnemy(who) then return not good end
	return false
end

local function feixiangEquipCards(player)
	return feixiangFilterNonPeach(sgs.QList2Table(player:getCards("e")))
end

local function feixiangHandCards(player)
	return feixiangFilterNonPeach(sgs.QList2Table(player:getCards("h")))
end

local function feixiangPickFrom(self, player, cards, judge, is_self)
	local use_cards = {}
	for _, c in ipairs(cards) do
		if feixiangRetrialGood(self, judge, c, is_self) then
			table.insert(use_cards, c)
		end
	end
	if #use_cards == 0 then return nil end
	if self:needToThrowArmor() and player:getArmor() then
		for _, c in ipairs(use_cards) do
			if c:getEffectiveId() == player:getArmor():getEffectiveId() then return c end
		end
	end
	self:sortByKeepValue(use_cards)
	return use_cards[1]
end

-- Collect enemies and friends once.
local function feixiangSplit(self)
	local enemies, friends = {}, {}
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if p:isAlive() then
			if feixiangIsEnemy(self, self.player, p) then table.insert(enemies, p)
			else table.insert(friends, p) end
		end
	end
	return enemies, friends
end

-- Pick the (target, card) pair to retry with. Returns nil when no legal card exists.
-- When the current judge card is a Peach, never pick an enemy as the retrial target,
-- and do not touch the Peach itself.
local function feixiangPickRetrial(self, judge, low_judge, enemies, friends, forced_who, peach_judge)
	local function enemy_equip_first()
		local best_p, best_c, best_good = nil, nil, false
		for _, p in ipairs(enemies) do
			for _, c in ipairs(feixiangEquipCards(p)) do
				local good = feixiangRetrialGood(self, judge, c, false)
				if good then return p, c, true end
				if not best_c then best_p, best_c = p, c end
			end
		end
		return best_p, best_c, best_good
	end
	local function enemy_hand_random()
		for _, p in ipairs(enemies) do
			local hand = feixiangHandCards(p)
			if #hand > 0 then return p, hand[math.random(1, #hand)] end
		end
	end
	local function own_then_friend_hand()
		local c = feixiangPickFrom(self, self.player, feixiangHandCards(self.player), judge, true)
		if c then return self.player, c end
		for _, p in ipairs(friends) do
			c = feixiangPickFrom(self, p, feixiangHandCards(p), judge, false)
			if c then return p, c end
		end
	end
	local function friendly_equip_lowest()
		local best_p, best_c = nil, nil
		local pair = {}
		for _, c in ipairs(feixiangEquipCards(self.player)) do table.insert(pair, {card = c, player = self.player}) end
		for _, p in ipairs(friends) do
			for _, c in ipairs(feixiangEquipCards(p)) do table.insert(pair, {card = c, player = p}) end
		end
		for _, entry in ipairs(pair) do
			if feixiangRetrialGood(self, judge, entry.card, entry.player:objectName() == self.player:objectName()) then
				if not best_c or self:getUseValue(entry.card) < self:getUseValue(best_c) then
					best_p, best_c = entry.player, entry.card
				end
			end
		end
		if best_c then return best_p, best_c end
		-- no good one: use the lowest-value friendly equipment
		for _, entry in ipairs(pair) do
			if not best_c or self:getUseValue(entry.card) < self:getUseValue(best_c) then
				best_p, best_c = entry.player, entry.card
			end
		end
		return best_p, best_c
	end

	if forced_who then
		local is_enemy = feixiangIsEnemy(self, self.player, forced_who)
		if is_enemy and not peach_judge then
			local equip = feixiangEquipCards(forced_who)
			if #equip > 0 then
				local c = feixiangPickFrom(self, forced_who, equip, judge, false)
				if not c then
					self:sortByKeepValue(equip)
					c = equip[1]
				end
				return forced_who, c
			end
			local hand = feixiangHandCards(forced_who)
			if #hand > 0 then return forced_who, hand[math.random(1, #hand)] end
			return nil
		end
		-- friend/self target: own or friend hand first, then friendly equipment
		local c = feixiangPickFrom(self, self.player, feixiangHandCards(self.player), judge, true)
		if c then return self.player, c end
		for _, p in ipairs(friends) do
			c = feixiangPickFrom(self, p, feixiangHandCards(p), judge, false)
			if c then return p, c end
		end
		return friendly_equip_lowest()
	end
	if low_judge and not peach_judge then
		-- low: enemy equipment first (good result or not, still strips the enemy)
		local p, c = enemy_equip_first()
		if p then return p, c end
		return enemy_hand_random()
	end
	-- high: own hand -> friend hand -> friendly lowest-value equipment
	local p, c = own_then_friend_hand()
	if p then return p, c end
	return friendly_equip_lowest()
end

sgs.ai_skill_playerchosen.feixiang = function(self, targets)
	local judge = self.player:getTag("feixiang_judge"):toJudge()
	if not judge or not judge.card then return nil end
	-- Peach judge: only retrial if a non-Peach card for us exists (never give Peach to enemy)
	local low_judge = self:getUseValue(judge.card) < feixiangLowJudgeThreshold
	local peach_judge = judge.card:isKindOf("Peach")
	local enemies, friends = feixiangSplit(self)
	local p, c = feixiangPickRetrial(self, judge, low_judge, enemies, friends, nil, peach_judge)
	if p then return p end
	return nil
end

sgs.ai_skill_cardchosen.feixiang = function(self, who, flags)
	local judge = self.player:getTag("feixiang_judge"):toJudge()
	if not judge or not judge.card then return nil end
	local low_judge = self:getUseValue(judge.card) < feixiangLowJudgeThreshold
	local peach_judge = judge.card:isKindOf("Peach")
	local enemies, friends = feixiangSplit(self)
	local p, c = feixiangPickRetrial(self, judge, low_judge, enemies, friends, who, peach_judge)
	if c then return c end
	-- no legal retrial card: fall back to any visible card of the given target
	local is_self = who:objectName() == self.player:objectName()
	local flag = is_self and "hes" or "es"
	local cards1 = sgs.QList2Table(who:getCards(flag))
	if #cards1 == 0 then return nil end
	return cards1[math.random(1, #cards1)]
end

sgs.ai_slash_prohibit.feixiang = function(self, from, to, card)
	if to:hasArmorEffect("EightDiagram")
		and (not from:hasWeapon("QinggangSword")) then
		if self:isEnemy(from,to) then
			local tianzi=self.room:findPlayerBySkillName("feixiang")
			if tianzi and self:isEnemy(from,tianzi) and #self.enemies>1 then
				return  true
			end
		end
	end

	return false
end
sgs.ai_skillProperty.feixiang = function(self)
	return "wizard_harm"
end

--[地震]
sgs.ai_skill_invoke.dizhen  = true
-- 地震: 判定红色时可观看目标手牌, 然后选「弃掉该牌(弃置)」或「放回牌堆顶(put)」。
-- 放回牌堆顶等于帮对手把牌翻新(还可能在摸牌阶段被摸到) —— 对敌人永远该选 discard;
-- 对友方(极少见, 地震一般打敌人)则放回。无此钩子时引擎会随机选, 一半概率白给。
sgs.ai_skill_choice.dizhen = function(self, choices, data)
	-- choice 名: put(放回) / discard(弃置); data 可能是目标或空, 用 current 目标兜底
	local target = nil
	if data then
		local ok, t = pcall(function() return data:toPlayer() end)
		if ok then target = t end
	end
	if not target then
		local cur = self.room:getCurrent()
		if cur then target = cur end
	end
	if choices:match("discard") and target and self:isEnemy(target) then return "discard" end
	if choices:match("put") then return "put" end
	return choices:split("+")[1]
end

--[天人]
table.insert(sgs.ai_global_flags, "tianrenslashsource")
table.insert(sgs.ai_global_flags, "tianrenjinksource")
local tianren_slash_filter = function(self, player, carduse)
	if not carduse then self.room:writeToConsole(debug.traceback()) end
	if carduse.card:isKindOf("TianrenCard") then
		sgs.tianrenslashsource = player
	else
		sgs.tianrenslashsource = nil
	end
end
table.insert(sgs.ai_choicemade_filter.cardUsed, tianren_slash_filter)
sgs.ai_skill_invoke.tianren = function(self,data)
	local pattern = data:toStringList()[1]

	if pattern=="slash" then
		if not self.player:isLord() then return end
		if sgs.tianrenslashsource then return false end
		local asked = data:toStringList()
		local prompt = asked[2]
		if self:askForCard("slash", prompt, 1) == "." then return false end

		local current = self.room:getCurrent()
		if self:isFriend(current) and current:getKingdom() == "zhan" and self:getOverflow(current) > 2 and not self:hasCrossbowEffect(current) then
			return true
		end

		local cards = self.player:getHandcards()
		for _, card in sgs.qlist(cards) do
			if isCard("Slash", card, self.player) then
				return false
			end
		end

		local lieges = self.room:getLieges("zhan", self.player)
		if lieges:isEmpty() then return false end
		local has_friend = false
		for _, p in sgs.qlist(lieges) do
			if not self:isEnemy(p) then
				has_friend = true
				break
			end
		end
		return has_friend
	end

	if pattern=="jink" then
		local asked = data:toStringList()
		local prompt = asked[2]
		if self:askForCard("jink", prompt, 1) == "." then
			return false
		end
		local cards = self.player:getHandcards()
		if sgs.tianrenjinksource then return false end
		for _, friend in ipairs(self.friends_noself) do
			if friend:getKingdom() == "zhan" and self:hasEightDiagramEffect(friend) then return true end
		end

		local current = self.room:getCurrent()
		if self:isFriend(current) and current:getKingdom() == "zhan" and self:getOverflow(current) > 2 then
			return true
		end

		for _, card in sgs.qlist(cards) do
			if isCard("Jink", card, self.player) then
				return false
			end
		end
		local lieges = self.room:getLieges("zhan", self.player)
		if lieges:isEmpty() then return end
		local has_friend = false
		for _, p in sgs.qlist(lieges) do
			if self:isFriend(p) or sgs.evaluatePlayerRole(p) == "neutral" then
				has_friend = true
				break
			end
		end
		return has_friend
	end

	return false
end
sgs.ai_choicemade_filter.skillInvoke.tianren = function(self, player, args)
	if args[#args] == "yes" then
		if (self.room:getTag("tianren_slash"):toBool()) then
			sgs.tianrenslashsource = player
		else
			sgs.tianrenjinksource = player
		end
	end
end
sgs.ai_skill_use_func.TianrenCard = function(card, use, self)
	self:sort(self.enemies, "defenseSlash")

	if not sgs.tianrentarget then table.insert(sgs.ai_global_flags, "tianrentarget") end
	sgs.tianrentarget = {}

	local dummy_use = { isDummy = true }
	dummy_use.to = sgs.SPlayerList()
	if self.player:hasFlag("slashTargetFix") then
		for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
			if p:hasFlag("SlashAssignee") then
				dummy_use.to:append(p)
			end
		end
	end
	local slash = sgs.cloneCard("slash")
	self:useCardSlash(slash, dummy_use)
	if dummy_use.card and dummy_use.to:length() > 0 then
		use.card = card
		for _, p in sgs.qlist(dummy_use.to) do
			table.insert(sgs.tianrentarget, p)
			if use.to then use.to:append(p) end
		end
	end
end
sgs.ai_choicemade_filter.cardResponded["@tianren-slash"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		sgs.updateIntention(player, sgs.tianrenslashsource, -40)
		sgs.tianrenslashsource = nil
		sgs.tianrentarget = nil
	elseif sgs.tianrenslashsource and player:objectName() == player:getRoom():getLieges("zhan", sgs.tianrenslashsource):last():objectName() then
		sgs.tianrenslashsource = nil
		sgs.tianrentarget = nil
	end
end
sgs.ai_skill_cardask["@tianren-slash"] = function(self, data)
	if not sgs.tianrenslashsource or not self:isFriend(sgs.tianrenslashsource) then return "." end

	local tianrentargets = {}
	for _, player in sgs.qlist(self.room:getAllPlayers()) do
		if player:hasFlag("tianrenTarget") then
			if self:isFriend(player) and not (self:needToLoseHp(player, sgs.tianrenslashsource, true) or self:getDamagedEffects(player, sgs.tianrenslashsource, true)) then return "." end
			table.insert(tianrentargets, player)
		end
	end

	if #tianrentargets == 0 then
		return self:getCardId("Slash") or "."
	end

	self:sort(tianrentargets, "defenseSlash")
	local slashes = self:getCards("Slash")
	for _, slash in ipairs(slashes) do
		for _, target in ipairs(tianrentargets) do
			if not self:slashProhibit(slash, target, sgs.tianrenslashsource) and self:slashIsEffective(slash, target, sgs.tianrenslashsource) then
				return slash:toString()
			end
		end
	end
	return "."
end
function sgs.ai_cardsview_valuable.tianren(self, class_name, player, need_lord)
	if self:touhouClassMatch(class_name, "Slash") and sgs.Sanguosha:getCurrentCardUseReason() == sgs.CardUseStruct_CARD_USE_REASON_RESPONSE_USE
		and not player:hasFlag("Global_tianrenFailed") and (need_lord == false or player:hasLordSkill("tianren")) then
		local current = self.room:getCurrent()
		if current:getKingdom() == "zhan" and self:getOverflow(current) > 2 and not self:hasCrossbowEffect(current) then
			self.player:setFlags("stack_overflow_jijiang")
			local isfriend = self:isFriend(current, player)
			self.player:setFlags("-stack_overflow_jijiang")
			if isfriend then return "@TianrenCard=." end
		end

		local cards = player:getHandcards()
		for _, card in sgs.qlist(cards) do
			if isCard("Slash", card, player) then return end
		end

		local lieges = self.room:getLieges("zhan", player)
		if lieges:isEmpty() then return end
		local has_friend = false
		for _, p in sgs.qlist(lieges) do
			self.player:setFlags("stack_overflow_jijiang")
			has_friend = self:isFriend(p, player)
			self.player:setFlags("-stack_overflow_jijiang")
			if has_friend then break end
		end
		if has_friend then return "@TianrenCard=." end
	end
end
sgs.ai_choicemade_filter.cardResponded["@tianren-jink"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		sgs.updateIntention(player, sgs.tianrenjinksource, -80)
		sgs.tianrenjinksource = nil
	elseif sgs.tianrenjinksource then
		local lieges = player:getRoom():getLieges("zhan", sgs.tianrenjinksource)
		if lieges and not lieges:isEmpty() then
			if player:objectName() == lieges:last():objectName() then
				sgs.tianrenjinksource = nil
			end
		end
	end
end
sgs.ai_skill_cardask["@tianren-jink"] = function(self)
	if not self.room:getLord() then return "." end
	local yuanshu = self.room:findPlayerBySkillName("weidi")
	if not sgs.tianrenjinksource and not yuanshu then sgs.tianrenjinksource = self.room:getLord() end
	if not sgs.tianrenjinksource then return "." end
	if not self:isFriend(sgs.tianrenjinksource) then return "." end
	return self:getCardId("Jink") or "."
end

--永江衣玖
--[雷羽]
-- iron chain spread: the player who first takes the elemental damage (chain == false) is the chain start.
-- When a friend uses us as the start with a thunder damage of 2+, let the chain pass (do not prevent),
-- so the spread hits the other chained enemies. The damage that actually reaches us is a chain damage,
-- so leiyu will still trigger and prevent it. Any damage arriving through the chain is always prevented.
sgs.ai_skill_invoke.leiyu = function(self, data)
	if not data then return true end
	local damage = data:toDamage()
	if not damage then return true end
	if damage.chain then return true end
	if damage.nature ~= sgs.DamageStruct_Thunder then return true end
	if damage.damage < 2 then return true end
	local from = damage.from
	if not from or from == self.player then return true end
	if not self:isFriend(from) then return true end
	return false
end

sgs.ai_damageInflicted.leiyu = function(self, damage)
	if damage.nature == sgs.DamageStruct_Thunder and damage.to:hasSkill("leiyu") then
			damage.damage=0
	end
	return damage
end
sgs.ai_benefitBySlashed.leiyu = function(self, card,source,target)
	if not card:isKindOf("ThunderSlash")  then return false end
	return true
end

-- leiyu transforms a card into a thunder slash; never pick an enemy wearing IronArmor
sgs.ai_slash_prohibit.leiyu = function(self, from, to, card)
	if not card or not card:isKindOf("ThunderSlash") then return false end
	if card:getSkillName() ~= "leiyu" then return false end
	return to:hasArmorEffect("IronArmor")
end

local leiyu_skill = {}
leiyu_skill.name = "leiyu"
table.insert(sgs.ai_skills, leiyu_skill)
function leiyu_skill.getTurnUseCard(self)
	if not sgs.Slash_IsAvailable(self.player) then return nil end
	local cards = self.player:getCards("hes")
	cards = self:touhouAppendExpandPileToList(self.player, cards)
	cards = sgs.QList2Table(cards)
	local candidates = {}
	for _, c in ipairs(cards) do
		if c:getSuit() == sgs.Card_Spade or c:getSuit() == sgs.Card_Heart then
			table.insert(candidates, c)
		end
	end
	if #candidates == 0 then return nil end
	self:sortByUseValue(candidates, true)
	local chosen = candidates[1]
	local suit = chosen:getSuitString()
	local number = chosen:getNumberString()
	local card_id = chosen:getEffectiveId()
	local skillcard = sgs.Card_Parse(("thunder_slash:leiyu[%s:%s]=%d"):format(suit, number, card_id))
	assert(skillcard)
	return skillcard
end

sgs.ai_view_as.leiyu = function(card, player, card_place, class_name)
	if class_name and class_name ~= "Slash" and class_name ~= "ThunderSlash" then return nil end
	if not class_name then
		local pattern = sgs.Sanguosha:getCurrentCardUsePattern()
		if not pattern or not pattern:find("slash") then return nil end
	end
	if card_place == sgs.Player_PlaceSpecial or card:hasFlag("using") then return nil end
	if card:getSuit() ~= sgs.Card_Spade and card:getSuit() ~= sgs.Card_Heart then return nil end
	local suit = card:getSuitString()
	local number = card:getNumberString()
	local card_id = card:getEffectiveId()
	return ("thunder_slash:leiyu[%s:%s]=%d"):format(suit, number, card_id)
end

local shizai_skill = {}
shizai_skill.name = "shizai"
table.insert(sgs.ai_skills, shizai_skill)
shizai_skill.getTurnUseCard = function(self)
	if not self.player:hasUsed("ShizaiCard") then
		return sgs.Card_Parse("@ShizaiCard=.")
	end
end
sgs.ai_skill_use_func.ShizaiCard = function(card, use, self)
	use.card = card
end
sgs.ai_use_priority.ShizaiCard = 2147483647

sgs.ai_skill_playerchosen.shizai = function(self, targets)
	local enemies = {}
	local friends = {}

	targets = sgs.QList2Table(targets)
	for _, t in ipairs(targets) do
		if self:isEnemy(t) then
			table.insert(enemies, t)
		else
			table.insert(friends, t)
		end
	end

	if #enemies > 0 then
		self:sort(enemies)
		return enemies[1]
	elseif #friends > 0 then
		self:sort(friends, "defense")
		return friends[1]
	end

	return targets[1]
end

--姬海棠果
--[快照]
function SmartAI:kuaizhaoValue(player)
	if player:isKongcheng() then return 0 end
	local value=0
	-- 竟然获得手牌列表，不是AI自己内部记录的内容
	for _, card in sgs.qlist(player:getHandcards()) do
		local flag = string.format("%s_%s_%s", "visible", global_room:getCurrent():objectName(), player:objectName())
		if  card:hasFlag("visible") or card:hasFlag(flag) then
			if card:isKindOf("BasicCard") then
				value = value + 10
			end
			if (card:isKindOf("BasicCard") or card:isNDTrick()) and card:isBlack() then
				value=value+10
			end
		else
			value=value+5
		end
	end
	return value
end
local kuaizhaoPlayerChosen = function(self)
	self:sort(self.enemies,"handcard")
	local enemies = self.enemies
	for _,p in pairs(self.enemies) do
		if not self.player:inMyAttackRange(p)
		or p:isKongcheng() then
			table.removeOne(enemies, p)
		end
	end

	if #enemies==0 then return nil end
	local compare_func = function(a, b)
		return self:kuaizhaoValue(a) > self:kuaizhaoValue(b)
	end
	table.sort(enemies, compare_func)
	if enemies[1] and self:kuaizhaoValue(enemies[1])>=20 then
		return enemies[1]
	end
	return nil
end
sgs.ai_skill_use["@@kuaizhao-card1"] = function(self)
	local target = kuaizhaoPlayerChosen(self)
	if not target then return end
	local hatate = self.player
	local cards = hatate:getHandcards()
	local cards_without_peach = {}
	for _, c in sgs.qlist(cards) do
		if not c:isKindOf("Peach") then
			table.insert(cards_without_peach, c)
		end
	end
	if #cards_without_peach == 0 then return end
	self:sortByUseValue(cards_without_peach, true)
	return "@KuaizhaoCard=" .. tostring(cards_without_peach[1]:getId()) .. "->" .. target:objectName()
end
sgs.ai_skill_use["@@kuaizhao-card2"] = function(self)
	local kuaizhao_black = string.split(self.player:property("kuaizhao_black"):toString(), "+")
	local kuaizhao_used = string.split(self.player:property("kuaizhao_used"):toString(), "+")
	local kuaizhao_notused = {}
	for _, idStr in ipairs(kuaizhao_black) do
		local card = sgs.Sanguosha:getCard(tonumber(idStr))
		if card:isAvailable(self.player) then
			local originalCardType = card:getClassName()
			local cardType = originalCardType
			if string.match(originalCardType, "Slash$") then cardType = "Slash" end
			if string.match(originalCardType, "Peach$") then cardType = "Peach" end
			if string.match(originalCardType, "Analeptic$") then cardType = "Analeptic" end
			if not table.contains(kuaizhao_used, cardType) and not table.contains(kuaizhao_notused, originalCardType) then
				table.insert(kuaizhao_notused, originalCardType)
			end
		end
	end
	if #kuaizhao_notused == 0 then return end
	local kuaizhao_notused_cards = {}
	for _, className in ipairs(kuaizhao_notused) do
		local view_as_card = sgs.Sanguosha:cloneCard(className, sgs.Card_NoSuit, 0)
		view_as_card:setSkillName("_kuaizhao")
		view_as_card:setCanRecast(false)
		view_as_card:deleteLater()
		table.insert(kuaizhao_notused_cards, view_as_card)
	end
	self:sortByUseValue(kuaizhao_notused_cards)
	local willUse
	local use = {to = sgs.SPlayerList(), isDummy = true}
	for _, card in ipairs(kuaizhao_notused_cards) do
		self:useCardByClassName(card, use)
		if use.card then
			willUse = card
			break
		end
	end
	if #kuaizhao_used == 0 then
		if self:getUseValue(willUse) < (sgs.ai_use_value.Slash - 0.1) then return end
	end
	local realUse = sgs.CardUseStruct()
	realUse.card = willUse
	realUse.to = use.to
	return realUse:toString()
end
sgs.ai_card_intention.KuaizhaoCard = 80

--[快照 国]
sgs.ai_skill_invoke.kuaizhao_hegemony = true
local kuaizhao_hegemony_skill = {}
kuaizhao_hegemony_skill.name = "kuaizhao_hegemony"
table.insert(sgs.ai_skills, kuaizhao_hegemony_skill)
function kuaizhao_hegemony_skill.getTurnUseCard(self)
	if self.player:hasUsed("KuaizhaoHegemonyCard") then return nil end
	return sgs.Card_Parse("@KuaizhaoHegemonyCard=.")
end
sgs.ai_skill_use_func.KuaizhaoHegemonyCard = function(card, use, self)
	self:sort(self.friends, "handcard")
	local to1, to2
	to1 = self.player --使用者锁定为自己。
	local dummy_use = { isDummy = true, to = sgs.SPlayerList()}
	local dummy_card=sgs.cloneCard("known_both_hegemony", sgs.Card_NoSuit, 0)
	dummy_card:setSkillName("_kuaizhao_hegemony")
	dummy_card:deleteLater()
	self:useTrickCard(dummy_card, dummy_use)

	if not dummy_use.card or dummy_use.to:isEmpty() then
		local targets = self.room:getOtherPlayers(self.player)
		local r = math.random(1, targets:length())
		targets=sgs.QList2Table(targets)
		to2 = targets[r]

	else
		to2 = dummy_use.to:first()
	end

	if to1 and to2 then
		use.card = card
		if use.to then
			use.to:append(to1)
			use.to:append(to2)
			if use.to:length() >= 2 then return end
		end
	end
end
sgs.ai_use_priority.KuaizhaoHegemonyCard = sgs.ai_use_priority.KnownBothHegemony

--秦心
--[能舞]
sgs.ai_skill_playerchosen.nengwudraw = function(self, targets)
	local target =self:touhouFindPlayerToDraw(true, 1, targets)
	if target then return target end
	return nil
end
sgs.ai_skill_playerchosen.nengwudiscard = function(self, targets)
	targets=sgs.QList2Table(targets)
	self:sort(targets,"handcard")
	for _,p in pairs(targets)do
		if self:isEnemy(p) and not self:touhouHandCardsFix(p) then
			return p
		end
	end
	return nil
end
sgs.ai_playerchosen_intention.nengwudraw = -40
sgs.ai_playerchosen_intention.nengwudiscard = 40
--[[sgs.ai_cardneed.nengwu = function(to, card, self)
	if not self:willSkipPlayPhase(to) then
		return  (not to:getWeapon() and  getCardsNum("Weapon",to,self.player)<1 and card:isKindOf("Weapon"))
		or (not to:getOffensiveHorse() and  getCardsNum("OffensiveHorse",to,self.player)<1 and card:isKindOf("OffensiveHorse"))
	end
end]]
--[希望]
sgs.ai_skill_cardask["@xiwang"] = function(self, data)
	local target = self.player:getTag("xiwang_target"):toPlayer()
	if not target or not self:isFriend(target) then return "." end

	local cards = self.player:getCards("hs")
	cards = sgs.QList2Table(cards)
	if #cards==0 then return "." end
	self:sortByUseValue(cards)
	return "$" .. cards[1]:getId()
end

sgs.ai_choicemade_filter.cardResponded["@xiwang"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		local target =player:getTag("xiwang_target"):toPlayer()
		if not target then return end
		sgs.updateIntention(player, target, -80)
	end
end

--宇佐见堇子
--[念力]
function SmartAI:nianliColor(cards)
	local black = 0
	local red = 0
	for _,c in pairs (cards) do
		if c:isBlack() then
			black = black +1
		else
			red = red + 1
		end
	end
	if black > red then
		return sgs.Card_Black
	else
		return sgs.Card_Red
	end
end

--念力
local nianli_skill = {}
nianli_skill.name = "nianli"
table.insert(sgs.ai_skills, nianli_skill)
nianli_skill.getTurnUseCard = function(self)
	-- 要什么NianliCard，直接视为牌就完事了，还不用处理有效性，直接默认AI
	-- 副作用就是会触发洗牌，但是平时堇子用神秘就会洗牌，所以无所谓啦
	if self.player.hasUsed("NianliCard") then return end
	if not self:isWeak(self.player) then
		local nianliCards={}
		if not self.player:hasUsed("nianlisnatch") then table.insert(nianliCards, "Snatch") end
		if not self.player:hasUsed("nianlislash") then table.insert(nianliCards, "Slash") end

		local cards = self.room:getNCards(2)
		self.room:returnToDrawPile(cards)
		local n = sgs.QList2Table(cards)
		return sgs.Card_Parse(nianliCards[1] .. ":nianli[to_be_decided:-1]=" .. tostring(n[1]) .. "+" .. tostring(n[2]))
	end
end
sgs.ai_skill_invoke.nianli = function(self)
	return not self:isWeak(self.player)
end
sgs.ai_skill_cardask["@nianli-discard"] = function(self)
	-- 看看能不能再发动一次
	local cards = sgs.QList2Table(self.player:getHandcards())
	if #cards > 0 then
		self:sortByCardNeed(cards)
		return "$" .. cards[#cards]:getEffectiveId()
	end
end

--[深秘] 暂无想法
-- guanxing-ai.lua 里面有默认的代码，暂时先用着吧
-- 主要是看自己要用杀还是用顺手。。。
-- is_frequent = true 的技能默认会自动处理

--密封梦魇堇子

local mengxiangJudge = function(self, player)
	return self:isEnemy(player) and (not player:isKongcheng())
end

sgs.ai_skill_invoke.mengxiang = function(self)
	if self.player:getHandcardNum() <= self.player:getMaxCards() then return false end

	local others, enemies, enemy = self.room:getOtherPlayers(self.player), {}
	for _, enemy in sgs.qlist(others) do
		if mengxiangJudge(self, enemy) then table.insert(enemies, enemy) end
	end

	if self.player:getHandcardNum() > self.player:getMaxCards() + #enemies then return false end

	-- tentative
	return true
end

sgs.ai_skill_use["@@mengxiang-card1"] = function(self)
	local others, enemies, enemy = self.room:getOtherPlayers(self.player), {}
	for _, enemy in sgs.qlist(others) do
		if mengxiangJudge(self, enemy) then table.insert(enemies, enemy) end
	end

	self:sort(enemies, "threat")

	local enemyNames = {}
	for _ = 1, self.player:getMark("mengxiang") do
		table.insert(enemyNames, enemies[_]:objectName())
	end

	return "@MengxiangTargetCard=.->" .. table.concat(enemyNames, "+")
end

sgs.ai_skill_use["@@mengxiang-card2"] = function(self)
	local targetPlayer, t
	for _, t in sgs.qlist(self.room:getAllPlayers()) do
		if t:hasFlag("mengxiangtarget") then targetPlayer = t break end
	end

	if not targetPlayer then return "." end
	local cards = sgs.QList2Table(targetPlayer:getHandcards())
	self:sortByUseValue(cards)
	local c
	for _, c in ipairs(cards) do
		local use = {isDummy = true, to = sgs.SPlayerList()}
		self:useCardByClassName(c, use)
		if use.card then
			local targets = {}
			for _, t in sgs.qlist(use.to) do
				table.insert(targets, t:objectName())
			end
			-- we don't use MengxiangCard since it cause trouble.
			local mes = sgs.LogMessage()
			mes.type = "$mengxiang"
			mes.from = self.player
			mes.to:append(targetPlayer)
			mes.arg = "mengxiang"
			mes.card_str = use.card:toString()
			self.room:sendLog(mes)
			return tostring(use.card:getId()) .. "->" .. table.concat(targets, "+")
		end
	end

	-- 亏炸！
	return "."
end

sgs.ai_skill_invoke.jishi = true

sgs.ai_skill_use["@@jishi"] = function(self)
	local list = sgs.QList2Table(self.player:getTag("jishi_tempcards"):toIntList())
	-- 相当无脑了
	return "@JishiCard:" .. table.concat(list, "+") .. "->."
end

--依神女苑&依神紫苑
--[俭奢]
--俭奢:其他角色的结束阶段开始时，你可以弃置一张手牌，令其选择一项：将手牌弃置至一张，若如此做，其回复1点体力；或摸一张牌，然后失去1点体力。
--俭奢: 暂时无脑弃牌发动
sgs.ai_skill_cardask["@jianshe-discard"] = function(self, data)
	if not self.player:canDiscard(self.player, "hes") then return "." end
	local target = self.room:getCurrent()
	if not target or target:isDead() then return "." end
	if not self:isEnemy(target) then return "." end

	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards ==0 then return "." end
	self:sortByCardNeed(cards)

	return "$" .. cards[1]:getId()
end
sgs.ai_choicemade_filter.cardResponded["@jianshe-discard"] = function(self, player, args)
	if args[#args] ~= "_nil_" then
		local target =self.room:getCurrent()
		if not target then return end
		sgs.updateIntention(player, target, 30)
	end
end

--俭奢: 暂时无脑给牌
sgs.ai_skill_discard.jianshe = function(self)
	local to_discard = {}
	local cards = self.player:getCards("hes")
	cards = sgs.QList2Table(cards)
	self:sortByKeepValue(cards)

	table.insert(to_discard, cards[1]:getEffectiveId())

	return to_discard
end

--极厄:出牌阶段限一次，你可以令至少一名手牌数小于其已损失体力值的角色各失去1点体力。
local ysjie_skill = {}
ysjie_skill.name = "ysjie"
table.insert(sgs.ai_skills, ysjie_skill)
ysjie_skill.getTurnUseCard = function(self, inclusive)
	if self.player:hasUsed("YsJieCard") then return nil end
	return sgs.Card_Parse("@YsJieCard=.")
end

sgs.ai_skill_use_func.YsJieCard=function(card,use,self)
	local targets = {}
	for _, p in sgs.qlist(self.room:getOtherPlayers(self.player)) do
		if self:isEnemy(p) and p:getHandcardNum() < p:getLostHp() then
			table.insert(targets, p)
		end
	end
	if #targets > 0 then
		use.card = card
		if use.to then
			for _,p in ipairs(targets) do
				use.to:append(p)
			end
			return
		end
	end
end
 sgs.ai_card_intention.YsJieCard = 50

--依神：锁定技，当你成为【杀】的目标后，若此牌使用者攻击范围内有其他战势力角色，其选择弃置一张牌或令【杀】无效。
sgs.ai_skill_invoke.yishen =  true
sgs.ai_skill_cardask["@yishen-discard"] = function(self, data)
	local target = self.player:getTag("yishen_target"):toPlayer()
	if self:isFriend(target)  then return "." end

	local cards = sgs.QList2Table(self.player:getCards("hes"))
	if #cards ==0 then return "." end
	self:sortByKeepValue(cards)
	return "$" .. cards[1]:getEffectiveId()
end

--SP丧面秦心
sgs.ai_skill_invoke.mianling = true
sgs.ai_skill_cardask["@mianling-exchange"] = function(self, data, pattern, target, target2, arg, arg2)
	local n = tonumber(arg)
	local cardIds, cards, card = self.player:getPile("qsmian"), {}
	for _, card in sgs.qlist(cardIds) do
		table.insert(cards, sgs.Sanguosha:getCard(card))
	end

	self:sortByUseValue(cards, true)
	local toThrow, i = {}
	for i = 1, n do
		table.insert(toThrow, cards[i]:getEffectiveId())
	end
	return "$" .. table.concat(toThrow, "+")
end

-- In fact I don't know if this can be used here
-- analaptic and peach will be dealt with later
local mlskill = {}
mlskill.name = "mianling"
table.insert(sgs.ai_skills, mlskill)
mlskill.getTurnUseCard = function(self)
	return sgs.Card_Parse("@MianlingCard=.")
end

sgs.ai_skill_use_func.MianlingCard=function(card,_use,self)
	local cardIds, cards, card = self.player:getPile("qsmian"), {}
	for _, card in sgs.qlist(cardIds) do
		cards:insert(sgs.Sanguosha:getCard(card))
	end
	self:sortByUseValue(cards)
	local c
	for _, c in ipairs(cards) do
		local use = {isDummy = true, to = sgs.SPlayerList()}
		self:useCardByClassName(c, use)
		if use.card then
			_use.card = sgs.Card_Parse("@MianlingCard=" .. use.card:getEffectiveId())
			if _use.to then
				for _, t in sgs.qlist(use.to) do
					_use.to:append(t)
				end
			end
			return
		end
	end
end

-- 飞香选人(改判): 对敌人为偏敌意
sgs.ai_playerchosen_intention.feixiang = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 20 or -20)
end
-- 石仔选人: 选敌人施压为偏敌意, 选友方为偏友好
sgs.ai_playerchosen_intention.shizai = function(self, from, to)
	sgs.updateIntention(from, to, self:isEnemy(to) and 30 or -20)
end
sgs.ai_skill_playerchosen.ximshang = sgs.ai_skill_playerchosen.damage


-- 伊吹萃香
--[与宴] 出牌阶段限一次：可与另一名角色各弃一张牌，然后令其中一名角色视为使用【酒】
local yuyan_skill = {}
yuyan_skill.name = "yuyan"
table.insert(sgs.ai_skills, yuyan_skill)
yuyan_skill.getTurnUseCard = function(self)
	if self.player:hasUsed("YuyanCard") then return nil end
	local cards = self.player:getCards("hs")
	if cards:isEmpty() then return nil end
	local list = sgs.QList2Table(cards)
	self:sortByKeepValue(list)
	return sgs.Card_Parse("@YuyanCard=" .. list[1]:getEffectiveId())
end
sgs.ai_use_value.YuyanCard = 2
sgs.ai_use_priority.YuyanCard = 1
sgs.ai_skill_use_func.YuyanCard = function(card, use, self)
	if self.player:isNude() then return end
	local target
	self:sort(self.enemies, "defense")
	for _, p in ipairs(self.enemies) do
		if not p:isNude() then target = p break end
	end
	if not target then
		for _, p in ipairs(self.friends_noself) do
			if not p:isNude() then target = p break end
		end
	end
	if target then
		use.card = card
		if use.to then use.to:append(target) end
	end
end
-- 与宴 喝酒选择: 提示 drink::<obj> 决定自己喝还是对方喝
sgs.ai_skill_invoke.yuyan = function(self, data)
	local target
	-- data 是 "drink::<obj>" 字符串或 player 变体
	if type(data) == "userdata" then
		local ok, p = pcall(function() return data:toPlayer() end)
		if ok then target = p end
	end
	if not target and type(data) == "string" then
		local obj = data:match("drink::(%w+)")
		if obj then target = self.room:findPlayer(obj) end
	end
	if not target then return true end
	-- 自己喝(酒)若能用: 自己受伤/有杀时更想要; 否则让敌人喝(消耗酒)
	if self.player:isWounded() or self:getCardsNum("Slash") > 0 then return true end
	return not self:isEnemy(target)
end
--[醉梦] 其他角色满足条件时可获得额外回合(回合结束时全员有人喝过酒)——总是发动
sgs.ai_skill_invoke.zuimeng = true
